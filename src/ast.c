#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

static void printIndent(int indent) {
    for (int i = 0; i < indent; i++) printf("  ");
}

void printAst(AstNode* node, int indent) {
    while (node != NULL) {
        printIndent(indent);
        switch (node->kind) {
            case AST_PROGRAM:
                printf("[PROGRAM]\n");
                printAst(node->data.program.declarations, indent + 1);
                break;
            case AST_VAR_DECL:
                printf("[VAR_DECL] %.*s (%.*s)", 
                    node->data.varDecl.modifier.length, node->data.varDecl.modifier.start,
                    node->data.varDecl.name.length, node->data.varDecl.name.start);
                if (node->data.varDecl.typeAnnotation) {
                    printf(" Type: ");
                    printAst(node->data.varDecl.typeAnnotation, 0);
                }
                if (node->data.varDecl.value) {
                    printf(" = ");
                    printAst(node->data.varDecl.value, 0);
                } else {
                    printf("\n");
                }
                break;
            case AST_TYPE_ALIAS:
                printf("[TYPE_ALIAS] %.*s -> %.*s\n",
                    node->data.typeAlias.target.length, node->data.typeAlias.target.start,
                    node->data.typeAlias.alias.length, node->data.typeAlias.alias.start);
                break;
            case AST_LITERAL:
                printf("%.*s\n", node->data.literal.token.length, node->data.literal.token.start);
                break;
            case AST_UNARY_EXPR:
                printf("[UNARY_EXPR] Op: '%.*s'\n", node->data.unaryExpr.op.length, node->data.unaryExpr.op.start);
                printAst(node->data.unaryExpr.right, indent + 1);
                break;
            case AST_BINARY_EXPR:
                printf("[BINARY_EXPR] Op: '%.*s'\n", node->data.binaryExpr.op.length, node->data.binaryExpr.op.start);
                printIndent(indent + 1); printf("Left:\n");
                printAst(node->data.binaryExpr.left, indent + 2);
                printIndent(indent + 1); printf("Right:\n");
                printAst(node->data.binaryExpr.right, indent + 2);
                break;
            case AST_GROUPING_EXPR:
                printf("[GROUPING_EXPR]\n");
                printAst(node->data.groupingExpr.expression, indent + 1);
                break;
            case AST_RUT_DECL: {
                printf("[RUT_DECL] %s%s%.*s (Return: ",
                    node->data.rutDecl.isPublic ? "pub " : "",
                    node->data.rutDecl.isAsync ? "@" : "",
                    node->data.rutDecl.name.length, node->data.rutDecl.name.start);
                if (node->data.rutDecl.returnType) {
                    printAst(node->data.rutDecl.returnType, 0);
                } else {
                    printf("void");
                }
                printf(")\n");

                if (node->data.rutDecl.params) {
                    printIndent(indent + 1); printf("Params:\n");
                    printAst(node->data.rutDecl.params, indent + 2);
                }
                printIndent(indent + 1); printf("Body:\n");
                printAst(node->data.rutDecl.body, indent + 2);
                break;
            }
            case AST_PARAM:
                printf("[PARAM] %.*s%s : ",
                    node->data.param.name.length, node->data.param.name.start,
                    node->data.param.isReference ? "&" : "");
                printAst(node->data.param.type, 0);
                printf("\n");
                break;
            case AST_BLOCK:
                printf("[BLOCK]\n");
                printAst(node->data.block.statements, indent + 1);
                break;
            case AST_RET_STMT:
                printf("[RET_STMT]");
                if (node->data.retStmt.value) {
                    printf(" ");
                    printAst(node->data.retStmt.value, 0);
                } else {
                    printf("\n");
                }
                break;
            case AST_EXPR_STMT:
                printf("[EXPR_STMT] ");
                printAst(node->data.exprStmt.expression, 0);
                break;
            case AST_CALL_EXPR:
                printf("[CALL_EXPR] %sCallee:\n", node->data.callExpr.isAsync ? "(Async) " : "");
                printAst(node->data.callExpr.callee, indent + 1);
                if (node->data.callExpr.arguments) {
                    printIndent(indent + 1); printf("Args:\n");
                    printAst(node->data.callExpr.arguments, indent + 2);
                }
                break;
            case AST_IF_STMT:
                printf("[IF_STMT] Condition:\n");
                printAst(node->data.ifStmt.condition, indent + 1);
                printIndent(indent); printf("Then:\n");
                printAst(node->data.ifStmt.thenBranch, indent + 1);
                if (node->data.ifStmt.elseBranch) {
                    printIndent(indent); printf("Else:\n");
                    printAst(node->data.ifStmt.elseBranch, indent + 1);
                }
                break;
            case AST_WHILE_STMT:
                printf("[WHILE_STMT] Condition:\n");
                printAst(node->data.whileStmt.condition, indent + 1);
                printIndent(indent); printf("Body:\n");
                printAst(node->data.whileStmt.body, indent + 1);
                break;
            case AST_LOOP_STMT:
                printf("[LOOP_STMT] Iterator: %.*s\n", 
                    node->data.loopStmt.iterator.length, node->data.loopStmt.iterator.start);
                printIndent(indent + 1); printf("Range: ");
                printAst(node->data.loopStmt.start, 0);
                printIndent(indent + 1); printf("To: ");
                printAst(node->data.loopStmt.end, 0);
                printIndent(indent); printf("Body:\n");
                printAst(node->data.loopStmt.body, indent + 1);
                break;
            case AST_STRUCT_DECL:
            case AST_UNION_DECL:
                printf("[%s_DECL] %s%.*s\n", 
                    node->kind == AST_STRUCT_DECL ? "STRUCT" : "UNION",
                    node->data.structUnionDecl.isPublic ? "pub " : "",
                    node->data.structUnionDecl.name.length, node->data.structUnionDecl.name.start);
                if (node->data.structUnionDecl.members) {
                    printIndent(indent + 1); printf("Members:\n");
                    printAst(node->data.structUnionDecl.members, indent + 2);
                }
                break;
            case AST_MEMBER:
                printf("[MEMBER] %.*s : ",
                    node->data.member.name.length, node->data.member.name.start);
                printAst(node->data.member.type, 0);
                printf("\n");
                break;
            case AST_MATCH_STMT:
                printf("[MATCH_STMT] Expression:\n");
                printAst(node->data.matchStmt.expression, indent + 1);
                printIndent(indent); printf("Cases:\n");
                printAst(node->data.matchStmt.cases, indent + 1);
                break;
            case AST_MATCH_CASE:
                printf("[MATCH_CASE] Pattern: ");
                if (node->data.matchCase.pattern) {
                    printAst(node->data.matchCase.pattern, 0);
                } else {
                    printf("_\n");
                }
                printIndent(indent); printf("Body:\n");
                printAst(node->data.matchCase.body, indent + 1);
                break;
            case AST_TYPE:
                printf("%.*s", node->data.type.base.length, node->data.type.base.start);
                if (node->data.type.dimensions) {
                    AstNode* dim = node->data.type.dimensions;
                    while (dim) {
                        printf("[");
                        printAst(dim, 0);
                        printf("]");
                        dim = dim->next;
                    }
                }
                break;
            case AST_INDEX_EXPR:
                printf("[INDEX_EXPR]\n");
                printIndent(indent + 1); printf("Target:\n");
                printAst(node->data.indexExpr.left, indent + 2);
                printIndent(indent + 1); printf("Index:\n");
                printAst(node->data.indexExpr.index, indent + 2);
                break;
            case AST_SLICE_EXPR:
                printf("[SLICE_EXPR]\n");
                printIndent(indent + 1); printf("Target:\n");
                printAst(node->data.sliceExpr.left, indent + 2);
                if (node->data.sliceExpr.start) {
                    printIndent(indent + 1); printf("Start:\n");
                    printAst(node->data.sliceExpr.start, indent + 2);
                }
                break;
        }
        node = node->next;
    }
}

void freeAst(AstNode* node) {
    if (node == NULL) return;
    switch (node->kind) {
        case AST_PROGRAM:
            freeAst(node->data.program.declarations);
            break;
        case AST_VAR_DECL:
            if (node->data.varDecl.typeAnnotation) freeAst(node->data.varDecl.typeAnnotation);
            if (node->data.varDecl.value) freeAst(node->data.varDecl.value);
            break;
        case AST_UNARY_EXPR:
            freeAst(node->data.unaryExpr.right);
            break;
        case AST_BINARY_EXPR:
            freeAst(node->data.binaryExpr.left);
            freeAst(node->data.binaryExpr.right);
            break;
        case AST_GROUPING_EXPR:
            freeAst(node->data.groupingExpr.expression);
            break;
        case AST_RUT_DECL:
            if (node->data.rutDecl.returnType) freeAst(node->data.rutDecl.returnType);
            freeAst(node->data.rutDecl.params);
            freeAst(node->data.rutDecl.body);
            break;
        case AST_PARAM:
            if (node->data.param.type) freeAst(node->data.param.type);
            break;
        case AST_BLOCK:
            freeAst(node->data.block.statements);
            break;
        case AST_RET_STMT:
            if (node->data.retStmt.value) freeAst(node->data.retStmt.value);
            break;
        case AST_EXPR_STMT:
            freeAst(node->data.exprStmt.expression);
            break;
        case AST_CALL_EXPR:
            freeAst(node->data.callExpr.callee);
            freeAst(node->data.callExpr.arguments);
            break;
        case AST_IF_STMT:
            freeAst(node->data.ifStmt.condition);
            freeAst(node->data.ifStmt.thenBranch);
            if (node->data.ifStmt.elseBranch) freeAst(node->data.ifStmt.elseBranch);
            break;
        case AST_WHILE_STMT:
            freeAst(node->data.whileStmt.condition);
            freeAst(node->data.whileStmt.body);
            break;
        case AST_LOOP_STMT:
            freeAst(node->data.loopStmt.start);
            freeAst(node->data.loopStmt.end);
            freeAst(node->data.loopStmt.body);
            break;
        case AST_STRUCT_DECL:
        case AST_UNION_DECL:
            freeAst(node->data.structUnionDecl.members);
            break;
        case AST_MEMBER:
            if (node->data.member.type) freeAst(node->data.member.type);
            break;
        case AST_MATCH_STMT:
            freeAst(node->data.matchStmt.expression);
            freeAst(node->data.matchStmt.cases);
            break;
        case AST_MATCH_CASE:
            if (node->data.matchCase.pattern) freeAst(node->data.matchCase.pattern);
            freeAst(node->data.matchCase.body);
            break;
        case AST_TYPE:
            if (node->data.type.dimensions) freeAst(node->data.type.dimensions);
            break;
        case AST_INDEX_EXPR:
            freeAst(node->data.indexExpr.left);
            freeAst(node->data.indexExpr.index);
            break;
        case AST_SLICE_EXPR:
            freeAst(node->data.sliceExpr.left);
            if (node->data.sliceExpr.start) freeAst(node->data.sliceExpr.start);
            if (node->data.sliceExpr.end) freeAst(node->data.sliceExpr.end);
            break;
        case AST_TYPE_ALIAS:
            break;
        case AST_LITERAL:
            break;
    }
    if (node->next) freeAst(node->next);
    free(node);
}