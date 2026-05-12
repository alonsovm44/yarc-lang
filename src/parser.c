#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

static void advance(Parser* p) {
    p->previous = p->current;
    for (;;) {
        p->current = scanToken(p->lexer);
        if (p->current.type != TOKEN_ERROR) break;
        fprintf(stderr, "Lexical Error at line %d: %.*s\n", p->current.line, p->current.length, p->current.start);
        p->hadError = true;
    }
}

static bool check(Parser* p, TokenType type) {
    return p->current.type == type;
}

static bool match(Parser* p, TokenType type) {
    if (!check(p, type)) return false;
    advance(p);
    return true;
}

static Token consume(Parser* p, TokenType type, const char* message) {
    if (p->current.type == type) {
        advance(p);
        return p->previous;
    }
    fprintf(stderr, "Parse Error at line %d: %s\n", p->current.line, message);
    p->hadError = true;
    return p->current;
}

static AstNode* newNode(AstKind kind) {
    AstNode* node = (AstNode*)malloc(sizeof(AstNode));
    node->kind = kind;
    node->next = NULL;
    return node;
}

static bool isTypeToken(TokenType type) {
    return (type >= TOKEN_VOID && type <= TOKEN_STR) || type == TOKEN_IDENTIFIER;
}

static AstNode* expression(Parser* p) {
    if (match(p, TOKEN_NUMBER) || match(p, TOKEN_STRING)) {
        AstNode* node = newNode(AST_LITERAL);
        node->data.literal.token = p->previous;
        return node;
    }
    return NULL;
}

static AstNode* varDeclaration(Parser* p) {
    AstNode* node = newNode(AST_VAR_DECL);
    node->data.varDecl.modifier = p->previous;
    node->data.varDecl.name = consume(p, TOKEN_IDENTIFIER, "Expect variable name.");
    node->data.varDecl.typeAnnotation.length = 0;
    node->data.varDecl.value = NULL;

    // Optional type annotation
    if (isTypeToken(p->current.type)) {
        advance(p);
        node->data.varDecl.typeAnnotation = p->previous;
    }

    // Optional initializer
    if (match(p, TOKEN_EQUAL)) {
        node->data.varDecl.value = expression(p);
    }

    return node;
}

static AstNode* typeAliasDeclaration(Parser* p) {
    AstNode* node = newNode(AST_TYPE_ALIAS);
    node->data.typeAlias.target = consume(p, TOKEN_IDENTIFIER, "Expect target type name.");
    consume(p, TOKEN_EQUAL, "Expect '=' after target type.");
    node->data.typeAlias.alias = consume(p, TOKEN_IDENTIFIER, "Expect new alias name.");
    return node;
}

static AstNode* declaration(Parser* p) {
    if (match(p, TOKEN_TYPE)) {
        return typeAliasDeclaration(p);
    } else if (match(p, TOKEN_MUT) || match(p, TOKEN_CON) || 
               match(p, TOKEN_PIN) || match(p, TOKEN_MOV)) {
        return varDeclaration(p);
    }
    
    advance(p); // Skip unknown for now
    return NULL;
}

AstNode* parse(Lexer* lexer) {
    Parser p;
    p.lexer = lexer;
    p.hadError = false;
    p.panicMode = false;
    advance(&p);

    AstNode* program = newNode(AST_PROGRAM);
    AstNode* head = NULL;
    AstNode* current = NULL;

    while (!match(&p, TOKEN_EOF)) {
        AstNode* decl = declaration(&p);
        if (decl) {
            if (head == NULL) {
                head = decl;
                current = decl;
            } else {
                current->next = decl;
                current = decl;
            }
        }
        if (p.hadError) break;
    }

    program->data.program.declarations = head;
    return p.hadError ? (freeAst(program), NULL) : program;
}