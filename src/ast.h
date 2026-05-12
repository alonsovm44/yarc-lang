#ifndef YARC_AST_H
#define YARC_AST_H

#include "token.h"

typedef enum {
    AST_PROGRAM,
    AST_VAR_DECL,
    AST_TYPE_ALIAS,
    AST_LITERAL
} AstKind;

typedef struct AstNode {
    AstKind kind;
    union {
        struct { struct AstNode* declarations; } program;
        struct {
            Token modifier;
            Token name;
            Token typeAnnotation;
            struct AstNode* value;
        } varDecl;
        struct { Token target; Token alias; } typeAlias;
        struct { Token token; } literal;
    } data;
    struct AstNode* next;
} AstNode;

void printAst(AstNode* node, int indent);
void freeAst(AstNode* node);

#endif