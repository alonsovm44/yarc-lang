#include <stdio.h>
#include "codegen_c.h"

static void emitRuntime(FILE* out) {
    fprintf(out, "// Yarc v1.0.0 Generated Code\n");
    fprintf(out, "#include <stdint.h>\n");
    fprintf(out, "#include <stddef.h>\n");
    fprintf(out, "#include <stdio.h>\n\n");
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
            fprintf(out, "return ");
            generateExpression(node->data.retStmt.value, out);
            fprintf(out, ";\n");
            break;
        case AST_RUT_DECL: {
            const char* retType = mapType(node->data.rutDecl.returnType);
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
        case AST_EXPR_STMT:
            generateExpression(node->data.exprStmt.expression, out);
            fprintf(out, ";\n");
            break;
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