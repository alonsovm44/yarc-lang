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
    fprintf(out, "typedef struct { void* ptr; size_t len; } y_ptr_t;\n\n");
}

static const char* mapType(Token type) {
    if (type.length == 0) return "int32_t"; // Default
    if (memcmp(type.start, "i32", 3) == 0) return "int32_t";
    if (memcmp(type.start, "i64", 3) == 0) return "int64_t";
    if (memcmp(type.start, "u32", 3) == 0) return "uint32_t";
    if (memcmp(type.start, "f32", 3) == 0) return "float";
    if (memcmp(type.start, "f64", 3) == 0) return "double";
    if (memcmp(type.start, "str", 3) == 0) return "y_ptr_t"; // str is a fat pointer
    if (memcmp(type.start, "void", 4) == 0) return "void";
    return "int32_t";
}

static void generateExpression(AstNode* node, FILE* out) {
    if (!node) return;
    switch (node->kind) {
        case AST_LITERAL:
            fprintf(out, "%.*s", node->data.literal.token.length, node->data.literal.token.start);
            break;
        case AST_BINARY_EXPR:
            generateExpression(node->data.binaryExpr.left, out);
            fprintf(out, " %.*s ", node->data.binaryExpr.op.length, node->data.binaryExpr.op.start);
            generateExpression(node->data.binaryExpr.right, out);
            break;
        case AST_UNARY_EXPR:
            if (node->data.unaryExpr.op.type == TOKEN_AT) {
                // Ownership transfer '@'. For C backend, we simply evaluate the operand.
                generateExpression(node->data.unaryExpr.right, out);
            } else {
                fprintf(out, "%.*s", node->data.unaryExpr.op.length, node->data.unaryExpr.op.start);
                generateExpression(node->data.unaryExpr.right, out);
            }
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
                fprintf(out, "%s %.*s", mapType(param->data.param.type), param->data.param.name.length, param->data.param.name.start);
                param = param->next;
                if (param) fprintf(out, ", ");
            }
            fprintf(out, ") {\n");
            generateNode(node->data.rutDecl.body, out, indent + 1);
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