#include <stdio.h>
#include <string.h>
#include "lexer.h"

void initLexer(Lexer* lexer, const char* source) {
    lexer->start = source;
    lexer->current = source;
    lexer->line = 1;
}

static int isAtEnd(Lexer* lexer) {
    return *lexer->current == '\0';
}

static char advance(Lexer* lexer) {
    lexer->current++;
    return lexer->current[-1];
}

static char peek(Lexer* lexer) {
    return *lexer->current;
}

static char peekNext(Lexer* lexer) {
    if (isAtEnd(lexer)) return '\0';
    return lexer->current[1];
}

static int match(Lexer* lexer, char expected) {
    if (isAtEnd(lexer)) return 0;
    if (*lexer->current != expected) return 0;
    lexer->current++;
    return 1;
}

static Token makeToken(Lexer* lexer, TokenType type) {
    Token token;
    token.type = type;
    token.start = lexer->start;
    token.length = (int)(lexer->current - lexer->start);
    token.line = lexer->line;
    return token;
}

static Token errorToken(Lexer* lexer, const char* message) {
    Token token;
    token.type = TOKEN_ERROR;
    token.start = message;
    token.length = (int)strlen(message);
    token.line = lexer->line;
    return token;
}

static void skipWhitespace(Lexer* lexer) {
    for (;;) {
        char c = peek(lexer);
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                advance(lexer);
                break;
            case '\n':
                lexer->line++;
                advance(lexer);
                break;
            case '(':
                if (peekNext(lexer) == '/') {
                    // Handle Yarc comments: (/ ... /)
                    advance(lexer); // (
                    advance(lexer); // /
                    while (!(peek(lexer) == '/' && peekNext(lexer) == ')') && !isAtEnd(lexer)) {
                        if (peek(lexer) == '\n') lexer->line++;
                        advance(lexer);
                    }
                    if (!isAtEnd(lexer)) {
                        advance(lexer); // /
                        advance(lexer); // )
                    }
                } else {
                    return;
                }
                break;
            default:
                return;
        }
    }
}

static TokenType checkKeyword(Lexer* lexer, int start, int length, const char* rest, TokenType type) {
    if (lexer->current - lexer->start == start + length &&
        memcmp(lexer->start + start, rest, length) == 0) {
        return type;
    }
    return TOKEN_IDENTIFIER;
}

static TokenType identifierType(Lexer* lexer) {
    switch (lexer->start[0]) {
        case 'b': return checkKeyword(lexer, 1, 2, "it", TOKEN_BIT);
        case 'c':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case 'a': return checkKeyword(lexer, 2, 2, "st", TOKEN_CAST);
                    case 'o': return checkKeyword(lexer, 2, 1, "n", TOKEN_CON);
                }
            }
            break;
        case 'e': return checkKeyword(lexer, 1, 3, "lse", TOKEN_ELSE);
        case 'f':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case '3': return checkKeyword(lexer, 2, 1, "2", TOKEN_F32);
                    case '6': return checkKeyword(lexer, 2, 1, "4", TOKEN_F64);
                }
            }
            break;
        case 'i':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case 'f': return TOKEN_IF;
                    case '8': return TOKEN_I8;
                    case '1': return checkKeyword(lexer, 2, 1, "6", TOKEN_I16);
                    case '3': return checkKeyword(lexer, 2, 1, "2", TOKEN_I32);
                    case '6': return checkKeyword(lexer, 2, 1, "4", TOKEN_I64);
                }
            }
            break;
        case 'l': return checkKeyword(lexer, 1, 3, "oop", TOKEN_LOOP);
        case 'm':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case 'a': return checkKeyword(lexer, 2, 3, "tch", TOKEN_MATCH);
                    case 'o': return checkKeyword(lexer, 2, 1, "v", TOKEN_MOV);
                    case 'u': return checkKeyword(lexer, 2, 1, "t", TOKEN_MUT);
                }
            }
            break;
        case 'p':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case 'i': return checkKeyword(lexer, 2, 1, "n", TOKEN_PIN);
                    case 'u': return checkKeyword(lexer, 2, 1, "b", TOKEN_PUB);
                }
            }
            break;
        case 'r':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case 'e': return checkKeyword(lexer, 2, 1, "t", TOKEN_RET);
                    case 'u': return checkKeyword(lexer, 2, 1, "t", TOKEN_RUT);
                }
            }
            break;
        case 's':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case 't': 
                        if (lexer->current - lexer->start > 2 && lexer->start[2] == 'r') {
                            if (lexer->current - lexer->start == 3) return TOKEN_STR;
                            return checkKeyword(lexer, 3, 3, "uct", TOKEN_STRUCT);
                        }
                        break;
                    case 'i': return checkKeyword(lexer, 2, 4, "zeof", TOKEN_SIZEOF);
                }
            }
            break;
        case 'u':
            if (lexer->current - lexer->start > 1) {
                switch (lexer->start[1]) {
                    case 'n':
                        if (lexer->current - lexer->start > 2) {
                            switch (lexer->start[2]) {
                                case 's': return checkKeyword(lexer, 3, 3, "afe", TOKEN_UNSAFE);
                                case 'i': return checkKeyword(lexer, 3, 2, "on", TOKEN_UNION);
                            }
                        }
                        break;
                    case 's': return checkKeyword(lexer, 2, 1, "e", TOKEN_USE);
                    case '8': return TOKEN_U8;
                    case '1': return checkKeyword(lexer, 2, 1, "6", TOKEN_U16);
                    case '3': return checkKeyword(lexer, 2, 1, "2", TOKEN_U32);
                    case '6': return checkKeyword(lexer, 2, 1, "4", TOKEN_U64);
                }
            }
            break;
        case 'v': return checkKeyword(lexer, 1, 3, "oid", TOKEN_VOID);
        case 'w': return checkKeyword(lexer, 1, 4, "hile", TOKEN_WHILE);
    }
    return TOKEN_IDENTIFIER;
}

static Token identifier(Lexer* lexer) { // Renamed from 'identifier' to 'primary' in thought process, but keeping 'identifier' for consistency with existing code.
    while ((peek(lexer) >= 'a' && peek(lexer) <= 'z') || 
           (peek(lexer) >= 'A' && peek(lexer) <= 'Z') || 
           (peek(lexer) >= '0' && peek(lexer) <= '9') || 
           peek(lexer) == '_') {
        advance(lexer);
    }
    return makeToken(lexer, identifierType(lexer));
}

static Token number(Lexer* lexer) {
    while (peek(lexer) >= '0' && peek(lexer) <= '9') advance(lexer);

    if (peek(lexer) == '.' && (peekNext(lexer) >= '0' && peekNext(lexer) <= '9')) {
        advance(lexer); // Consume '.'
        while (peek(lexer) >= '0' && peek(lexer) <= '9') advance(lexer);
    }

    return makeToken(lexer, TOKEN_NUMBER);
}

static Token string(Lexer* lexer) {
    while (peek(lexer) != '"' && !isAtEnd(lexer)) {
        if (peek(lexer) == '\n') lexer->line++;
        advance(lexer);
    }

    if (isAtEnd(lexer)) return errorToken(lexer, "Unterminated string.");

    advance(lexer); // The closing "
    return makeToken(lexer, TOKEN_STRING);
}

Token scanToken(Lexer* lexer) {
    skipWhitespace(lexer);
    lexer->start = lexer->current;

    if (isAtEnd(lexer)) return makeToken(lexer, TOKEN_EOF);

    char c = advance(lexer);

    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') return identifier(lexer);
    if (c >= '0' && c <= '9') return number(lexer);

    switch (c) {
        case '(': return makeToken(lexer, TOKEN_LPAREN);
        case ')': return makeToken(lexer, TOKEN_RPAREN);
        case '{': return makeToken(lexer, TOKEN_LBRACE);
        case '}': return makeToken(lexer, TOKEN_RBRACE);
        case '[': return makeToken(lexer, TOKEN_LBRACKET);
        case ']': return makeToken(lexer, TOKEN_RBRACKET);
        case ',': return makeToken(lexer, TOKEN_COMMA);
        case '-': return makeToken(lexer, TOKEN_MINUS);
        case '+': return makeToken(lexer, TOKEN_PLUS);
        case '/': return makeToken(lexer, TOKEN_SLASH);
        case '*': return makeToken(lexer, TOKEN_STAR);
        case '%': return makeToken(lexer, TOKEN_PERCENT);
        case '&': return makeToken(lexer, TOKEN_AMPERSAND);
        case '$': return makeToken(lexer, TOKEN_DOLLAR);
        case '@': return makeToken(lexer, TOKEN_AT);
        case '!':
            return makeToken(lexer, match(lexer, '=') ? TOKEN_BANG_EQUAL : TOKEN_BANG);
        case '=':
            return makeToken(lexer, match(lexer, '=') ? TOKEN_EQUAL_EQUAL : TOKEN_EQUAL);
        case '<':
            return makeToken(lexer, match(lexer, '=') ? TOKEN_LESS_EQUAL : TOKEN_LESS);
        case '>':
            return makeToken(lexer, match(lexer, '=') ? TOKEN_GREATER_EQUAL : TOKEN_GREATER);
        case '.':
            if (match(lexer, '.')) return makeToken(lexer, TOKEN_DOT_DOT);
            return makeToken(lexer, TOKEN_DOT);
        case '"': return string(lexer);
    }

    return errorToken(lexer, "Unexpected character.");
}