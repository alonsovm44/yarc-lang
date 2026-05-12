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

typedef enum {
    PREC_NONE,
    PREC_ASSIGNMENT, // =
    PREC_COMPARISON, // < > !=
    PREC_TERM,       // + -
    PREC_FACTOR,     // * / %
    PREC_UNARY,      // - !
    PREC_CALL,       // . () [] (not implemented yet)
    PREC_PRIMARY
} Precedence;

typedef AstNode* (*ParseFn)(Parser* p);
typedef AstNode* (*InfixParseFn)(Parser* p, AstNode* left);

typedef struct {
    ParseFn prefix;
    InfixParseFn infix;
    Precedence precedence;
} ParseRule;

// Forward declarations for parsing functions
static AstNode* expression(Parser* p);
static AstNode* primary(Parser* p);
static AstNode* call(Parser* p, AstNode* left);
static AstNode* unary(Parser* p);
static AstNode* binary(Parser* p, AstNode* left);
static AstNode* grouping(Parser* p);
static AstNode* asyncPrefix(Parser* p);
static AstNode* statement(Parser* p);
static AstNode* block(Parser* p);
static AstNode* ifStatement(Parser* p);
static AstNode* whileStatement(Parser* p);
static AstNode* loopStatement(Parser* p);
static AstNode* matchStatement(Parser* p);
static AstNode* indexOrSlice(Parser* p, AstNode* left);
static AstNode* forcedSlice(Parser* p);

// Rule table (defined later)
static ParseRule rules[];

static ParseRule* getRule(TokenType type) {
    return &rules[type];
}

static AstNode* parsePrecedence(Parser* p, Precedence precedence) {
    advance(p);
    ParseFn prefixRule = getRule(p->previous.type)->prefix;
    if (prefixRule == NULL) {
        fprintf(stderr, "Parse Error at line %d: Expect expression.\n", p->previous.line);
        p->hadError = true;
        return NULL;
    }

    AstNode* expr = prefixRule(p);

    while (precedence <= getRule(p->current.type)->precedence) {
        advance(p);
        InfixParseFn infixRule = getRule(p->previous.type)->infix;
        expr = infixRule(p, expr);
    }
    return expr;
}

// --- Prefix parsing functions ---
static AstNode* primary(Parser* p) {
    if (p->previous.type == TOKEN_NUMBER || p->previous.type == TOKEN_STRING || p->previous.type == TOKEN_IDENTIFIER) {
        AstNode* node = newNode(AST_LITERAL);
        node->data.literal.token = p->previous;
        return node;
    }
    fprintf(stderr, "Parse Error at line %d: Expect expression.\n", p->previous.line);
    p->hadError = true;
    return NULL;
}

static AstNode* grouping(Parser* p) {
    AstNode* node = newNode(AST_GROUPING_EXPR);
    node->data.groupingExpr.expression = expression(p); // Parse inner expression
    consume(p, TOKEN_RPAREN, "Expect ')' after expression.");
    return node;
}

static AstNode* indexOrSlice(Parser* p, AstNode* left) {
    AstNode* start = NULL;
    if (!check(p, TOKEN_DOT_DOT)) {
        start = expression(p);
    }
    
    if (match(p, TOKEN_DOT_DOT)) {
        AstNode* node = newNode(AST_SLICE_EXPR);
        node->data.sliceExpr.left = left;
        node->data.sliceExpr.start = start;
        node->data.sliceExpr.end = check(p, TOKEN_RBRACKET) ? NULL : expression(p);
        consume(p, TOKEN_RBRACKET, "Expect ']' after slice.");
        return node;
    } else {
        AstNode* node = newNode(AST_INDEX_EXPR);
        node->data.indexExpr.left = left;
        node->data.indexExpr.index = start;
        consume(p, TOKEN_RBRACKET, "Expect ']' after index.");
        return node;
    }
}

static AstNode* forcedSlice(Parser* p) {
    // Operator '$' ensures a fat pointer context
    return parsePrecedence(p, PREC_CALL);
}

static AstNode* call(Parser* p, AstNode* left) {
    AstNode* node = newNode(AST_CALL_EXPR);
    node->data.callExpr.callee = left;
    node->data.callExpr.arguments = NULL;
    node->data.callExpr.isAsync = false;

    AstNode* head = NULL;
    AstNode* current = NULL;
    if (!check(p, TOKEN_RPAREN)) {
        do {
            AstNode* arg = expression(p);
            if (head == NULL) head = arg;
            else current->next = arg;
            current = arg;
        } while (match(p, TOKEN_COMMA));
    }
    consume(p, TOKEN_RPAREN, "Expect ')' after arguments.");
    node->data.callExpr.arguments = head;
    return node;
}

static AstNode* unary(Parser* p) {
    AstNode* node = newNode(AST_UNARY_EXPR);
    node->data.unaryExpr.op = p->previous;
    node->data.unaryExpr.right = parsePrecedence(p, PREC_UNARY);
    return node;
}

static AstNode* asyncPrefix(Parser* p) {
    Token op = p->previous;
    AstNode* expr = parsePrecedence(p, PREC_CALL);
    if (expr != NULL && expr->kind == AST_CALL_EXPR) {
        expr->data.callExpr.isAsync = true;
        return expr;
    }
    AstNode* node = newNode(AST_UNARY_EXPR);
    node->data.unaryExpr.op = op;
    node->data.unaryExpr.right = expr;
    return node;
}

static AstNode* parseType(Parser* p) {
    if (!((p->current.type >= TOKEN_VOID && p->current.type <= TOKEN_STR) || p->current.type == TOKEN_IDENTIFIER)) {
        return NULL;
    }
    advance(p);
    Token baseType = p->previous;
    
    AstNode* typeNode = newNode(AST_TYPE);
    typeNode->data.type.base = baseType;
    typeNode->data.type.dimensions = NULL;
    
    AstNode* head = NULL;
    AstNode* current = NULL;
    
    while (match(p, TOKEN_LBRACKET)) {
        AstNode* dim = expression(p);
        consume(p, TOKEN_RBRACKET, "Expect ']' after array dimension.");
        
        if (head == NULL) {
            head = dim;
            current = dim;
        } else {
            current->next = dim;
            current = dim;
        }
    }
    typeNode->data.type.dimensions = head;
    return typeNode;
}

static AstNode* varDeclaration(Parser* p) {
    AstNode* node = newNode(AST_VAR_DECL);
    node->data.varDecl.modifier = p->previous;
    node->data.varDecl.name = consume(p, TOKEN_IDENTIFIER, "Expect variable name.");
    node->data.varDecl.typeAnnotation = parseType(p);
    node->data.varDecl.value = NULL;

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

static AstNode* rutDeclaration(Parser* p, bool isPublic, bool isAsync) {
    Token name = consume(p, TOKEN_IDENTIFIER, "Expect routine name.");
    consume(p, TOKEN_LPAREN, "Expect '(' after routine name.");

    AstNode* paramsHead = NULL;
    AstNode* paramsCurrent = NULL;
    if (!check(p, TOKEN_RPAREN)) {
        do {
            AstNode* param = newNode(AST_PARAM);
            param->data.param.name = consume(p, TOKEN_IDENTIFIER, "Expect parameter name.");
            
            // Handle reference indicator: x& i32
            param->data.param.isReference = match(p, TOKEN_AMPERSAND);
            param->data.param.type = parseType(p);
            if (param->data.param.type == NULL) {
                fprintf(stderr, "Error at line %d: Expect parameter type.\n", p->current.line);
                p->hadError = true;
            }
            if (paramsHead == NULL) paramsHead = param;
            else paramsCurrent->next = param;
            paramsCurrent = param;
        } while (match(p, TOKEN_COMMA));
    }
    consume(p, TOKEN_RPAREN, "Expect ')' after parameters.");

    AstNode* returnType = NULL;
    if (!isAsync) {
        returnType = parseType(p);
    }

    consume(p, TOKEN_LBRACE, "Expect '{' before routine body.");
    AstNode* body = block(p);

    AstNode* node = newNode(AST_RUT_DECL);
    node->data.rutDecl.name = name;
    node->data.rutDecl.params = paramsHead;
    node->data.rutDecl.returnType = returnType;
    node->data.rutDecl.body = body;
    node->data.rutDecl.isPublic = isPublic;
    node->data.rutDecl.isAsync = isAsync;
    return node;
}

static AstNode* structUnionDeclaration(Parser* p, bool isPublic, AstKind kind) {
    Token name = consume(p, TOKEN_IDENTIFIER, "Expect name.");
    consume(p, TOKEN_LBRACE, "Expect '{' before body.");

    AstNode* head = NULL;
    AstNode* current = NULL;

    while (!check(p, TOKEN_RBRACE) && !check(p, TOKEN_EOF)) {
        AstNode* member = newNode(AST_MEMBER);
        member->data.member.name = consume(p, TOKEN_IDENTIFIER, "Expect member name.");
        
        // In Yarc, members are 'name type'
        member->data.member.type = parseType(p);
        if (member->data.member.type == NULL) {
            fprintf(stderr, "Error at line %d: Expect member type.\n", p->current.line);
            p->hadError = true;
        }

        if (head == NULL) head = member;
        else current->next = member;
        current = member;
    }

    consume(p, TOKEN_RBRACE, "Expect '}' after body.");

    AstNode* node = newNode(kind);
    node->data.structUnionDecl.name = name;
    node->data.structUnionDecl.members = head;
    node->data.structUnionDecl.isPublic = isPublic;
    return node;
}

static AstNode* matchStatement(Parser* p) {
    AstNode* condition = expression(p);
    consume(p, TOKEN_LBRACE, "Expect '{' after match expression.");

    AstNode* casesHead = NULL;
    AstNode* casesCurrent = NULL;

    while (!check(p, TOKEN_RBRACE) && !check(p, TOKEN_EOF)) {
        AstNode* matchCase = newNode(AST_MATCH_CASE);
        
        // Check for wildcard '_' identifier
        if (check(p, TOKEN_IDENTIFIER) && p->current.length == 1 && p->current.start[0] == '_') {
            advance(p);
            matchCase->data.matchCase.pattern = NULL; // Wildcard representation
        } else {
            matchCase->data.matchCase.pattern = expression(p);
        }

        consume(p, TOKEN_LBRACE, "Expect '{' before case body.");
        matchCase->data.matchCase.body = block(p);

        if (casesHead == NULL) {
            casesHead = matchCase;
            casesCurrent = matchCase;
        } else {
            casesCurrent->next = matchCase;
            casesCurrent = matchCase;
        }
    }

    consume(p, TOKEN_RBRACE, "Expect '}' after match cases.");

    AstNode* node = newNode(AST_MATCH_STMT);
    node->data.matchStmt.expression = condition;
    node->data.matchStmt.cases = casesHead;
    return node;
}

static AstNode* ifStatement(Parser* p) {
    consume(p, TOKEN_LPAREN, "Expect '(' after 'if'.");
    AstNode* condition = expression(p);
    consume(p, TOKEN_RPAREN, "Expect ')' after condition.");

    consume(p, TOKEN_LBRACE, "Expect '{' before if body.");
    AstNode* thenBranch = block(p);
    AstNode* elseBranch = NULL;

    if (match(p, TOKEN_ELSE)) {
        if (match(p, TOKEN_IF)) {
            elseBranch = ifStatement(p);
        } else {
            consume(p, TOKEN_LBRACE, "Expect '{' before else body.");
            elseBranch = block(p);
        }
    }

    AstNode* node = newNode(AST_IF_STMT);
    node->data.ifStmt.condition = condition;
    node->data.ifStmt.thenBranch = thenBranch;
    node->data.ifStmt.elseBranch = elseBranch;
    return node;
}

static AstNode* whileStatement(Parser* p) {
    consume(p, TOKEN_LPAREN, "Expect '(' after 'while'.");
    AstNode* condition = expression(p);
    consume(p, TOKEN_RPAREN, "Expect ')' after condition.");

    consume(p, TOKEN_LBRACE, "Expect '{' before while body.");
    AstNode* body = block(p);

    AstNode* node = newNode(AST_WHILE_STMT);
    node->data.whileStmt.condition = condition;
    node->data.whileStmt.body = body;
    return node;
}

static AstNode* loopStatement(Parser* p) {
    Token iterator = consume(p, TOKEN_IDENTIFIER, "Expect iterator name after 'loop'.");
    AstNode* start = expression(p);
    consume(p, TOKEN_DOT_DOT, "Expect '..' in loop range.");
    AstNode* end = expression(p);

    consume(p, TOKEN_LBRACE, "Expect '{' before loop body.");
    AstNode* body = block(p);

    AstNode* node = newNode(AST_LOOP_STMT);
    node->data.loopStmt.iterator = iterator;
    node->data.loopStmt.start = start;
    node->data.loopStmt.end = end;
    node->data.loopStmt.body = body;
    return node;
}

static AstNode* statement(Parser* p) {
    if (match(p, TOKEN_RET)) {
        AstNode* node = newNode(AST_RET_STMT);
        node->data.retStmt.value = NULL;
        if (!check(p, TOKEN_RBRACE)) {
            node->data.retStmt.value = expression(p);
        }
        return node;
    }

    if (match(p, TOKEN_IF)) {
        return ifStatement(p);
    }

    if (match(p, TOKEN_WHILE)) {
        return whileStatement(p);
    }

    if (match(p, TOKEN_LOOP)) {
        return loopStatement(p);
    }

    if (match(p, TOKEN_MATCH)) {
        return matchStatement(p);
    }

    if (match(p, TOKEN_MUT) || match(p, TOKEN_CON) || match(p, TOKEN_PIN) || match(p, TOKEN_MOV)) {
        return varDeclaration(p);
    }

    AstNode* node = newNode(AST_EXPR_STMT);
    node->data.exprStmt.expression = expression(p);
    return node;
}

static AstNode* block(Parser* p) {
    AstNode* head = NULL;
    AstNode* current = NULL;

    while (!check(p, TOKEN_RBRACE) && !check(p, TOKEN_EOF)) {
        AstNode* stmt = statement(p);
        if (stmt) {
            if (head == NULL) head = stmt;
            else current->next = stmt;
            current = stmt;
        }
    }

    consume(p, TOKEN_RBRACE, "Expect '}' after block.");
    AstNode* node = newNode(AST_BLOCK);
    node->data.block.statements = head;
    return node;
}

// --- Infix parsing functions ---
static AstNode* binary(Parser* p, AstNode* left) {
    AstNode* node = newNode(AST_BINARY_EXPR);
    node->data.binaryExpr.left = left;
    node->data.binaryExpr.op = p->previous;
    Precedence precedence = getRule(p->previous.type)->precedence;
    node->data.binaryExpr.right = parsePrecedence(p, (Precedence)(precedence + 1));
    return node;
}

// The main expression entry point
static AstNode* expression(Parser* p) {
    return parsePrecedence(p, PREC_ASSIGNMENT);
}

// The rule table
static ParseRule rules[] = {
    // Prefix rules
    [TOKEN_LPAREN]    = {grouping, call,   PREC_CALL},
    [TOKEN_LBRACKET]  = {NULL,     indexOrSlice, PREC_CALL},
    [TOKEN_MINUS]     = {unary,    binary, PREC_TERM}, // Unary minus, binary minus
    [TOKEN_BANG]      = {unary,    NULL,   PREC_UNARY}, // Unary NOT
    [TOKEN_NUMBER]    = {primary,  NULL,   PREC_NONE},
    [TOKEN_STRING]    = {primary,  NULL,   PREC_NONE},
    [TOKEN_IDENTIFIER]= {primary,  NULL,   PREC_NONE},

    // Infix rules
    [TOKEN_PLUS]      = {NULL,     binary, PREC_TERM},
    [TOKEN_STAR]      = {NULL,     binary, PREC_FACTOR},
    [TOKEN_SLASH]     = {NULL,     binary, PREC_FACTOR},
    [TOKEN_PERCENT]   = {NULL,     binary, PREC_FACTOR},
    [TOKEN_EQUAL]     = {NULL,     binary, PREC_ASSIGNMENT},
    [TOKEN_EQUAL_EQUAL]= {NULL,    binary, PREC_COMPARISON},
    [TOKEN_LESS]      = {NULL,     binary, PREC_COMPARISON},
    [TOKEN_GREATER]   = {NULL,     binary, PREC_COMPARISON},
    [TOKEN_LESS_EQUAL] = {NULL,    binary, PREC_COMPARISON},
    [TOKEN_GREATER_EQUAL]= {NULL,  binary, PREC_COMPARISON},
    [TOKEN_BANG_EQUAL]= {NULL,     binary, PREC_COMPARISON}, // For !=

    // Other tokens (no prefix or infix rule for expressions)
    [TOKEN_RPAREN]    = {NULL, NULL, PREC_NONE},
    [TOKEN_LBRACE]    = {NULL, NULL, PREC_NONE},
    [TOKEN_RBRACE]    = {NULL, NULL, PREC_NONE},
    [TOKEN_LBRACKET]  = {NULL, NULL, PREC_NONE},
    [TOKEN_RBRACKET]  = {NULL, NULL, PREC_NONE},
    [TOKEN_COMMA]     = {NULL, NULL, PREC_NONE},
    [TOKEN_AMPERSAND] = {unary, NULL, PREC_UNARY},
    [TOKEN_DOLLAR]    = {forcedSlice, NULL, PREC_UNARY},
    [TOKEN_AT]        = {asyncPrefix, NULL, PREC_UNARY},
    [TOKEN_DOT]       = {NULL, NULL, PREC_NONE},
    [TOKEN_DOT_DOT]   = {NULL, NULL, PREC_NONE},
    [TOKEN_EOF]       = {NULL, NULL, PREC_NONE},
    [TOKEN_ERROR]     = {NULL, NULL, PREC_NONE},

    // Keywords (no expression rules for now) - fill in all token types
    [TOKEN_RUT]       = {NULL, NULL, PREC_NONE}, [TOKEN_MUT] = {NULL, NULL, PREC_NONE},
    [TOKEN_CON]       = {NULL, NULL, PREC_NONE}, [TOKEN_PIN] = {NULL, NULL, PREC_NONE},
    [TOKEN_MOV]       = {NULL, NULL, PREC_NONE}, [TOKEN_PUB] = {NULL, NULL, PREC_NONE},
    [TOKEN_RET]       = {NULL, NULL, PREC_NONE}, [TOKEN_USE] = {NULL, NULL, PREC_NONE},
    [TOKEN_TYPE]      = {NULL, NULL, PREC_NONE}, [TOKEN_STRUCT] = {NULL, NULL, PREC_NONE},
    [TOKEN_UNION]     = {NULL, NULL, PREC_NONE}, [TOKEN_IF] = {NULL, NULL, PREC_NONE},
    [TOKEN_ELSE]      = {NULL, NULL, PREC_NONE}, [TOKEN_LOOP] = {NULL, NULL, PREC_NONE},
    [TOKEN_WHILE]     = {NULL, NULL, PREC_NONE}, [TOKEN_MATCH] = {NULL, NULL, PREC_NONE},
    [TOKEN_UNSAFE]    = {NULL, NULL, PREC_NONE}, [TOKEN_CAST] = {NULL, NULL, PREC_NONE},
    [TOKEN_SIZEOF]    = {NULL, NULL, PREC_NONE}, [TOKEN_TYPEOF] = {NULL, NULL, PREC_NONE},
    [TOKEN_VOID]      = {NULL, NULL, PREC_NONE}, [TOKEN_I8] = {NULL, NULL, PREC_NONE},
    [TOKEN_I16]       = {NULL, NULL, PREC_NONE}, [TOKEN_I32] = {NULL, NULL, PREC_NONE},
    [TOKEN_I64]       = {NULL, NULL, PREC_NONE}, [TOKEN_U8] = {NULL, NULL, PREC_NONE},
    [TOKEN_U16]       = {NULL, NULL, PREC_NONE}, [TOKEN_U32] = {NULL, NULL, PREC_NONE},
    [TOKEN_U64]       = {NULL, NULL, PREC_NONE}, [TOKEN_F32] = {NULL, NULL, PREC_NONE},
    [TOKEN_F64]       = {NULL, NULL, PREC_NONE}, [TOKEN_BIT] = {NULL, NULL, PREC_NONE},
    [TOKEN_STR]       = {NULL, NULL, PREC_NONE},
};

static AstNode* declaration(Parser* p) {
    bool isPublic = match(p, TOKEN_PUB);
    bool isAsync = match(p, TOKEN_AT);

    if (match(p, TOKEN_RUT)) {
        return rutDeclaration(p, isPublic, isAsync);
    }
    
    if (match(p, TOKEN_STRUCT)) {
        return structUnionDeclaration(p, isPublic, AST_STRUCT_DECL);
    }
    
    if (match(p, TOKEN_UNION)) {
        return structUnionDeclaration(p, isPublic, AST_UNION_DECL);
    }

    if (isAsync) {
        fprintf(stderr, "Error at line %d: Only routines can be async.\n", p->previous.line);
        p->hadError = true;
    }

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