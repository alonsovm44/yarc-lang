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
                if (node->data.varDecl.typeAnnotation.length > 0) {
                    printf(" Type: %.*s", node->data.varDecl.typeAnnotation.length, node->data.varDecl.typeAnnotation.start);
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
            if (node->data.varDecl.value) freeAst(node->data.varDecl.value);
            break;
        case AST_TYPE_ALIAS:
            break;
        case AST_LITERAL:
            break;
    }
    if (node->next) freeAst(node->next);
    free(node);
}