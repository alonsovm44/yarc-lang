#ifndef YARC_PARSER_H
#define YARC_PARSER_H

#include "lexer.h"
#include "ast.h"
#include <stdbool.h>

typedef struct {
    Lexer* lexer;
    Token current;
    Token previous;
    bool hadError;
    bool panicMode;
} Parser;

AstNode* parse(Lexer* lexer);

#endif