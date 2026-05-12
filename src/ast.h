#ifndef YARC_AST_H
#define YARC_AST_H

#include "token.h"
#include <stdbool.h>

typedef enum {
    AST_PROGRAM,
    AST_VAR_DECL,
    AST_TYPE_ALIAS,
    AST_LITERAL,
    AST_UNARY_EXPR,
    AST_BINARY_EXPR,
    AST_GROUPING_EXPR,
    AST_BLOCK,
    AST_RUT_DECL,
    AST_PARAM,
    AST_RET_STMT,
    AST_EXPR_STMT,
    AST_CALL_EXPR,
    AST_IF_STMT,
    AST_WHILE_STMT,
    AST_LOOP_STMT,
    AST_STRUCT_DECL,
    AST_UNION_DECL,
    AST_MEMBER,
    AST_MATCH_STMT,
    AST_MATCH_CASE,
    AST_TYPE,
    AST_INDEX_EXPR,
    AST_SLICE_EXPR
} AstKind;

typedef struct AstNode {
    AstKind kind;
    union {
        struct { struct AstNode* declarations; } program;
        struct {
            Token modifier;
            Token name;
            struct AstNode* typeAnnotation;
            struct AstNode* value;
        } varDecl;
        struct { Token target; Token alias; } typeAlias;
        struct { Token token; } literal; // For numbers, strings, identifiers
        struct {
            Token op;
            struct AstNode* right;
        } unaryExpr;
        struct {
            struct AstNode* left;
            Token op;
            struct AstNode* right;
        } binaryExpr;
        struct {
            struct AstNode* expression;
        } groupingExpr;
        struct {
            Token name;
            struct AstNode* returnType;
            struct AstNode* params;
            struct AstNode* body;
            bool isPublic;
            bool isAsync;
        } rutDecl;
        struct {
            Token name;
            struct AstNode* type;
            bool isReference;
        } param;
        struct {
            struct AstNode* statements;
        } block;
        struct { struct AstNode* value; } retStmt;
        struct { struct AstNode* expression; } exprStmt;
        struct {
            struct AstNode* callee;
            struct AstNode* arguments;
            bool isAsync;
        } callExpr;
        struct {
            struct AstNode* condition;
            struct AstNode* thenBranch;
            struct AstNode* elseBranch;
        } ifStmt;
        struct {
            struct AstNode* condition;
            struct AstNode* body;
        } whileStmt;
        struct {
            Token iterator;
            struct AstNode* start;
            struct AstNode* end;
            struct AstNode* body;
        } loopStmt;
        struct {
            Token name;
            struct AstNode* members;
            bool isPublic;
        } structUnionDecl;
        struct {
            Token name;
            struct AstNode* type;
        } member;
        struct {
            struct AstNode* expression;
            struct AstNode* cases;
        } matchStmt;
        struct {
            struct AstNode* pattern;
            struct AstNode* body;
        } matchCase;
        struct {
            Token base;
            struct AstNode* dimensions;
        } type;
        struct {
            struct AstNode* left;
            struct AstNode* index;
        } indexExpr;
        struct {
            struct AstNode* left;
            struct AstNode* start;
            struct AstNode* end;
        } sliceExpr;
    } data;
    struct AstNode* next;
} AstNode;

void printAst(AstNode* node, int indent);
void freeAst(AstNode* node);

#endif