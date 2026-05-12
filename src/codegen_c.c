#include <stdio.h>
#include <string.h>
#include "codegen_c.h"

static void emitRuntime(FILE* out) {
    fprintf(out, "// Yarc v1.0.0 Generated Code (C Backend)\n");
    fprintf(out, "#include <stdint.h>\n");
    fprintf(out, "#include <stddef.h>\n");
    fprintf(out, "#include <stdio.h>\n");
    fprintf(out, "#include <stdlib.h>\n");
    fprintf(out, "#include <pthread.h>\n\n");
    fprintf(out, "typedef struct { void* ptr; size_t len; } y_ptr_t;\n");
    fprintf(out, "static inline size_t y_bounds_check(size_t idx, size_t len, int line) {\n");
    fprintf(out, "  if (idx >= len) { fprintf(stderr, \"Bounds check failed at line %%d (index %%zu >= len %%zu)\\n\", line, idx, len); exit(1); }\n");
    fprintf(out, "  return idx;\n");
    fprintf(out, "}\n\n");
}

typedef struct RoutineSymbol {
    const char* name;
    int length;
    AstNode* node;
    struct RoutineSymbol* next;
} RoutineSymbol;

static RoutineSymbol* routineRegistry = NULL;

typedef struct Symbol {
    const char* name;
    int length;
    bool isReference;
    struct Symbol* next;
} Symbol;

static Symbol* symbolTable = NULL;

static void addSymbol(Token name, bool isReference) {
    Symbol* s = (Symbol*)malloc(sizeof(Symbol));
    s->name = name.start;
    s->length = name.length;
    s->isReference = isReference;
    s->next = symbolTable;
    symbolTable = s;
}

static void clearSymbols() {
    while (symbolTable) {
        Symbol* tmp = symbolTable;
        symbolTable = symbolTable->next;
        free(tmp);
    }
}

static bool isReferenceSymbol(Token name) {
    Symbol* s = symbolTable;
    while (s) {
        if (s->length == name.length && memcmp(s->name, name.start, name.length) == 0) {
            return s->isReference;
        }
        s = s->next;
    }
    return false;
}

static void registerRoutine(AstNode* node) {
    if (node->kind != AST_RUT_DECL) return;
    RoutineSymbol* rs = (RoutineSymbol*)malloc(sizeof(RoutineSymbol));
    rs->name = node->data.rutDecl.name.start;
    rs->length = node->data.rutDecl.name.length;
    rs->node = node;
    rs->next = routineRegistry;
    routineRegistry = rs;
}

static RoutineSymbol* findRoutine(Token name) {
    RoutineSymbol* rs = routineRegistry;
    while (rs) {
        if (rs->length == name.length && 
            memcmp(rs->name, name.start, name.length) == 0) {
            return rs;
        }
        rs = rs->next;
    }
    return NULL;
}

static const char* mapType(AstNode* typeNode) {
    if (typeNode == NULL) return "int32_t"; // Default
    
    // If it's an array, it's a fat pointer in C backend
    if (typeNode->data.type.dimensions != NULL) {
        return "y_ptr_t";
    }

    Token type = typeNode->data.type.base;
    if (memcmp(type.start, "i32", 3) == 0) return "int32_t";
    if (memcmp(type.start, "i64", 3) == 0) return "int64_t";
    if (memcmp(type.start, "u32", 3) == 0) return "uint32_t";
    if (memcmp(type.start, "f32", 3) == 0) return "float";
    if (memcmp(type.start, "f64", 3) == 0) return "double";
    if (memcmp(type.start, "str", 3) == 0) return "y_ptr_t";
    if (memcmp(type.start, "void", 4) == 0) return "void";
    return "int32_t";
}

static void generateExpression(AstNode* node, FILE* out) {
    if (!node) return;
    switch (node->kind) {
        case AST_LITERAL:
            if (node->data.literal.token.type == TOKEN_IDENTIFIER && isReferenceSymbol(node->data.literal.token)) {
                fprintf(out, "(*%.*s)", node->data.literal.token.length, node->data.literal.token.start);
            } else {
                fprintf(out, "%.*s", node->data.literal.token.length, node->data.literal.token.start);
            }
            break;
        case AST_BINARY_EXPR:
            generateExpression(node->data.binaryExpr.left, out);
            fprintf(out, " %.*s ", node->data.binaryExpr.op.length, node->data.binaryExpr.op.start);
            generateExpression(node->data.binaryExpr.right, out);
            break;
        case AST_UNARY_EXPR:
            if (node->data.unaryExpr.op.type == TOKEN_AT || node->data.unaryExpr.op.type == TOKEN_DOLLAR) {
                // '@' (move) or '$' (slice) - evaluate as fat pointer
                generateExpression(node->data.unaryExpr.right, out);
            } else {
                fprintf(out, "%.*s", node->data.unaryExpr.op.length, node->data.unaryExpr.op.start);
                generateExpression(node->data.unaryExpr.right, out);
            }
            break;
        case AST_INDEX_EXPR:
            fprintf(out, "((int32_t*)(");
            generateExpression(node->data.indexExpr.left, out);
            fprintf(out, ".ptr))[y_bounds_check(");
            generateExpression(node->data.indexExpr.index, out);
            fprintf(out, ", ");
            generateExpression(node->data.indexExpr.left, out);
            fprintf(out, ".len, %d)]", node->data.indexExpr.index->kind == AST_LITERAL ? node->data.indexExpr.index->data.literal.token.line : 0);
            break;
        case AST_SLICE_EXPR:
            fprintf(out, "(y_ptr_t){ .ptr = (int32_t*)(");
            generateExpression(node->data.sliceExpr.left, out);
            fprintf(out, ".ptr) + ");
            if (node->data.sliceExpr.start) generateExpression(node->data.sliceExpr.start, out);
            else fprintf(out, "0");
            fprintf(out, ", .len = ");
            generateExpression(node->data.sliceExpr.left, out);
            fprintf(out, ".len - (");
            if (node->data.sliceExpr.start) generateExpression(node->data.sliceExpr.start, out);
            else fprintf(out, "0");
            fprintf(out, ") }");
            break;
        case AST_CALL_EXPR:
            generateExpression(node->data.callExpr.callee, out);
            fprintf(out, "(");
            AstNode* arg = node->data.callExpr.arguments;
            while (arg) {
                generateExpression(arg, out);
                arg = arg->next;
                if (arg) fprintf(out, ", ");
            }
            fprintf(out, ")");
            break;
        default: break;
    }
}

static void generateNode(AstNode* node, FILE* out, int indent) {
    for (int i = 0; i < indent; i++) fprintf(out, "  ");

    switch (node->kind) {
        case AST_VAR_DECL: {
            addSymbol(node->data.varDecl.name, false);
            const char* type = mapType(node->data.varDecl.typeAnnotation);
            fprintf(out, "%s %.*s", type, node->data.varDecl.name.length, node->data.varDecl.name.start);
            if (node->data.varDecl.value) {
                fprintf(out, " = ");
                generateExpression(node->data.varDecl.value, out);
            }
            fprintf(out, ";\n");
            break;
        }
        case AST_RET_STMT:
            if (node->data.retStmt.value) {
                fprintf(out, "return ");
                generateExpression(node->data.retStmt.value, out);
                fprintf(out, ";\n");
            } else {
                fprintf(out, "return;\n");
            }
            break;
        case AST_RUT_DECL: {
            const char* retType = mapType(node->data.rutDecl.returnType);
            clearSymbols();
            Token name = node->data.rutDecl.name;

            // Async Infrastructure: Argument structure and wrapper for pthreads
            fprintf(out, "typedef struct {\n");
            AstNode* p = node->data.rutDecl.params;
            int pi = 0;
            while (p) {
                fprintf(out, "  %s _%d;\n", mapType(p->data.param.type), pi++);
                p = p->next;
            }
            fprintf(out, "} __args_%.*s;\n\n", name.length, name.start);

            fprintf(out, "void* __wrapper_%.*s(void* varg) {\n", name.length, name.start);
            fprintf(out, "  __args_%.*s* a = (__args_%.*s*)varg;\n", name.length, name.start, name.length, name.start);
            fprintf(out, "  %.*s(", name.length, name.start);
            p = node->data.rutDecl.params; pi = 0;
            while (p) {
                fprintf(out, "a->_%d", pi++);
                p = p->next;
                if (p) fprintf(out, ", ");
            }
            fprintf(out, ");\n  free(a);\n  return NULL;\n}\n\n");

            fprintf(out, "%s %.*s(", retType, node->data.rutDecl.name.length, node->data.rutDecl.name.start);
            
            AstNode* param = node->data.rutDecl.params;
            while (param) {
                addSymbol(param->data.param.name, param->data.param.isReference);
                fprintf(out, "%s%s %.*s", mapType(param->data.param.type), 
                        param->data.param.isReference ? "*" : "",
                        param->data.param.name.length, param->data.param.name.start);
                param = param->next;
                if (param) fprintf(out, ", ");
            }
            fprintf(out, ") {\n");
            generateNode(node->data.rutDecl.body, out, indent + 1);
            clearSymbols();
            fprintf(out, "}\n\n");
            break;
        }
        case AST_BLOCK: {
            AstNode* stmt = node->data.block.statements;
            while (stmt) {
                generateNode(stmt, out, indent);
                stmt = stmt->next;
            }
            break;
        }
        case AST_IF_STMT:
            fprintf(out, "if (");
            generateExpression(node->data.ifStmt.condition, out);
            fprintf(out, ") {\n");
            generateNode(node->data.ifStmt.thenBranch, out, indent + 1);
            fprintf(out, "}");
            if (node->data.ifStmt.elseBranch) {
                fprintf(out, " else {\n");
                generateNode(node->data.ifStmt.elseBranch, out, indent + 1);
                fprintf(out, "}");
            }
            fprintf(out, "\n");
            break;
        case AST_EXPR_STMT: {
            AstNode* expr = node->data.exprStmt.expression;
            if (expr->kind == AST_CALL_EXPR && expr->data.callExpr.isAsync) {
                // Handle async routine spawning via pthreads
                Token name = expr->data.callExpr.callee->data.literal.token;
                fprintf(out, "{\n");
                for (int i = 0; i < indent + 1; i++) fprintf(out, "  ");
                fprintf(out, "__args_%.*s* __a = malloc(sizeof(__args_%.*s));\n", 
                        name.length, name.start, name.length, name.start);
                
                AstNode* arg = expr->data.callExpr.arguments;
                int ai = 0;
                while (arg) {
                    for (int i = 0; i < indent + 1; i++) fprintf(out, "  ");
                    fprintf(out, "__a->_%d = ", ai++);
                    generateExpression(arg, out);
                    fprintf(out, ";\n");
                    arg = arg->next;
                }
                for (int i = 0; i < indent + 1; i++) fprintf(out, "  ");
                fprintf(out, "pthread_t __t;\n");
                for (int i = 0; i < indent + 1; i++) fprintf(out, "  ");
                fprintf(out, "pthread_create(&__t, NULL, __wrapper_%.*s, __a);\n", name.length, name.start);
                for (int i = 0; i < indent + 1; i++) fprintf(out, "  ");
                fprintf(out, "pthread_detach(__t);\n");
                for (int i = 0; i < indent; i++) fprintf(out, "  ");
                fprintf(out, "}\n");
            } else {
                generateExpression(expr, out);
                fprintf(out, ";\n");
            }
            break;
        }
        default:
            fprintf(out, "// Unsupported node kind\n");
            break;
    }
}

void generateC(AstNode* node, FILE* out) {
    emitRuntime(out);
    
    // If it's a program node, iterate through declarations
    if (node->kind == AST_PROGRAM) {
        AstNode* current = node->data.program.declarations;
        while (current) {
            generateNode(current, out, 0);
            current = current->next;
        }
    } else {
        generateNode(node, out, 0);
    }
}