#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "codegen_c.h"
#include "ir.h"
#include "lower.h"

static char* readFile(const char* path) {
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        fprintf(stderr, "Could not open file \"%s\".\n", path);
        exit(74);
    }

    fseek(file, 0L, SEEK_END);
    size_t fileSize = ftell(file);
    rewind(file);

    char* buffer = (char*)malloc(fileSize + 1);
    if (buffer == NULL) {
        fprintf(stderr, "Not enough memory to read \"%s\".\n", path);
        exit(74);
    }
    size_t bytesRead = fread(buffer, sizeof(char), fileSize, file);
    if (bytesRead < fileSize) {
        fprintf(stderr, "Could not read file \"%s\".\n", path);
        exit(74);
    }
    buffer[bytesRead] = '\0';

    fclose(file);
    return buffer;
}

static const char* tokenTypeToString(TokenType type) {
    switch (type) {
        case TOKEN_RUT: return "RUT"; case TOKEN_MUT: return "MUT";
        case TOKEN_CON: return "CON"; case TOKEN_PIN: return "PIN";
        case TOKEN_MOV: return "MOV"; case TOKEN_PUB: return "PUB";
        case TOKEN_RET: return "RET"; case TOKEN_USE: return "USE";
        case TOKEN_TYPE: return "TYPE"; case TOKEN_STRUCT: return "STRUCT";
        case TOKEN_UNION: return "UNION"; case TOKEN_IF: return "IF";
        case TOKEN_ELSE: return "ELSE"; case TOKEN_LOOP: return "LOOP";
        case TOKEN_WHILE: return "WHILE"; case TOKEN_MATCH: return "MATCH";
        case TOKEN_UNSAFE: return "UNSAFE"; case TOKEN_CAST: return "CAST";
        case TOKEN_SIZEOF: return "SIZEOF"; case TOKEN_TYPEOF: return "TYPEOF";
        case TOKEN_VOID: return "VOID"; case TOKEN_I8: return "I8";
        case TOKEN_I16: return "I16"; case TOKEN_I32: return "I32";
        case TOKEN_I64: return "I64"; case TOKEN_U8: return "U8";
        case TOKEN_U16: return "U16"; case TOKEN_U32: return "U32";
        case TOKEN_U64: return "U64"; case TOKEN_F32: return "F32";
        case TOKEN_F64: return "F64"; case TOKEN_BIT: return "BIT";
        case TOKEN_STR: return "STR"; case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_NUMBER: return "NUMBER"; case TOKEN_STRING: return "STRING";
        case TOKEN_PLUS: return "PLUS"; case TOKEN_MINUS: return "MINUS";
        case TOKEN_STAR: return "STAR"; case TOKEN_SLASH: return "SLASH";
        case TOKEN_PERCENT: return "PERCENT"; case TOKEN_EQUAL: return "EQUAL";
        case TOKEN_BANG: return "BANG"; case TOKEN_LESS: return "LESS";
        case TOKEN_GREATER: return "GREATER"; case TOKEN_AMPERSAND: return "AMPERSAND";
        case TOKEN_DOLLAR: return "DOLLAR"; case TOKEN_AT: return "AT";
        case TOKEN_EQUAL_EQUAL: return "EQUAL_EQUAL";
        case TOKEN_GREATER_EQUAL: return "GREATER_EQUAL";
        case TOKEN_LESS_EQUAL: return "LESS_EQUAL";
        case TOKEN_DOT: return "DOT"; case TOKEN_DOT_DOT: return "DOT_DOT";
        case TOKEN_LPAREN: return "LPAREN"; case TOKEN_RPAREN: return "RPAREN";
        case TOKEN_LBRACE: return "LBRACE"; case TOKEN_RBRACE: return "RBRACE";
        case TOKEN_LBRACKET: return "LBRACKET"; case TOKEN_RBRACKET: return "RBRACKET";
        case TOKEN_COMMA: return "COMMA"; case TOKEN_EOF: return "EOF";
        case TOKEN_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

static void runLexer(const char* source) {
    Lexer lexer;
    initLexer(&lexer, source);

    printf("%-4s %-15s %s\n", "LINE", "TYPE", "LEXEME");
    printf("--------------------------------------\n");

    for (;;) {
        Token token = scanToken(&lexer);
        
        if (token.type == TOKEN_ERROR) {
            printf("Line %d: ERROR: %.*s\n", token.line, token.length, token.start);
            break;
        }

        printf("%-4d %-15s '%.*s'\n", 
               token.line, tokenTypeToString(token.type), token.length, token.start);
        
        if (token.type == TOKEN_EOF) break;
    }
}

static void runParser(const char* source) {
    Lexer lexer;
    initLexer(&lexer, source);
    AstNode* ast = parse(&lexer);
    if (ast) {
        printAst(ast, 0);
        freeAst(ast);
    }
}

static void runEmitIr(const char* source) {
    Lexer lexer;
    initLexer(&lexer, source);
    AstNode* ast = parse(&lexer);
    if (ast) {
        IrModule* ir = lowerAst(ast);
        printIr(ir, stdout);
        freeIr(ir);
        freeAst(ast);
    }
}

static void runCodegenC(const char* source) {
    Lexer lexer;
    initLexer(&lexer, source);
    AstNode* ast = parse(&lexer);
    if (ast) {
        generateC(ast, stdout);
        freeAst(ast);
    }
}

static void compileBinary(const char* path, bool keep) {
    char* source = readFile(path);
    
    Lexer lexer;
    initLexer(&lexer, source);
    AstNode* ast = parse(&lexer);
    
    if (!ast) {
        free(source);
        return;
    }

    // Generate C output filename
    char cPath[256];
    memset(cPath, 0, sizeof(cPath));
    strncpy(cPath, path, sizeof(cPath) - 3);
    char* dot = strrchr(cPath, '.');
    if (dot) *dot = '\0';
    strcat(cPath, ".c");

    // Generate binary filename
    char binPath[256];
    strcpy(binPath, cPath);
    char* binDot = strrchr(binPath, '.');
    if (binDot) *binDot = '\0';
#ifdef _WIN32
    strcat(binPath, ".exe");
#endif

    FILE* outFile = fopen(cPath, "w");
    if (!outFile) {
        fprintf(stderr, "Could not create temporary file %s\n", cPath);
        exit(1);
    }

    generateC(ast, outFile);
    fclose(outFile);
    
    // Invoke GCC with pthread support
    char command[1024];
    sprintf(command, "gcc %s -o %s -lpthread", cPath, binPath);
    
    int result = system(command);
    if (result == 0) {
        printf("Compilation successful: %s\n", binPath);
    } else {
        fprintf(stderr, "GCC error: %d\n", result);
    }

    if (!keep) {
        remove(cPath);
    }

    freeAst(ast);
    free(source);
}

int main(int argc, const char* argv[]) {
    if (argc == 1) {
        printf("Yarc Compiler v1.0.0\n");
        printf("Usage:\n");
        printf("  yarc -c <file> [--keep | -k]  Compile to binary\n");
        printf("  yarc --lex <file>  Display tokens\n");
        printf("  yarc --ast <file>  Display AST\n");
        printf("  yarc --c   <file>  Generate C code\n");
        printf("  yarc --emit-ir <file>  Display lowered IR\n");
        return 0;
    }

    if (argc == 3 && strcmp(argv[1], "--lex") == 0) {
        char* source = readFile(argv[2]);
        runLexer(source);
        free(source);
    } else if (argc == 3 && strcmp(argv[1], "--ast") == 0) {
        char* source = readFile(argv[2]);
        runParser(source);
        free(source);
    } else if (argc == 3 && strcmp(argv[1], "--c") == 0) {
        char* source = readFile(argv[2]);
        runCodegenC(source);
        free(source);
    } else if (argc == 3 && strcmp(argv[1], "--emit-ir") == 0) {
        char* source = readFile(argv[2]);
        runEmitIr(source);
        free(source);
    } else if (argc >= 3 && strcmp(argv[1], "-c") == 0) {
        bool keep = false;
        if (argc == 4 && (strcmp(argv[3], "--keep") == 0 || strcmp(argv[3], "-k") == 0)) {
            keep = true;
        }
        compileBinary(argv[2], keep);
    } else {
        return 64;
    }

    return 0;
}