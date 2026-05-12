#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "lower.h"

typedef struct {
    const char* name;
    int length;
} InvalidatedVar;

typedef struct {
    int tempCount;
    IrInst* head;
    IrInst* tail;
    InvalidatedVar* invalidated;
    int invCount;
    int invCap;
} LowerCtx;

static bool isInvalidated(LowerCtx* ctx, Token token) {
    for (int i = 0; i < ctx->invCount; i++) {
        if (ctx->invalidated[i].length == token.length &&
            memcmp(ctx->invalidated[i].name, token.start, token.length) == 0) {
            return true;
        }
    }
    return false;
}

static void invalidate(LowerCtx* ctx, Token token) {
    if (ctx->invCount >= ctx->invCap) {
        ctx->invCap = ctx->invCap == 0 ? 8 : ctx->invCap * 2;
        ctx->invalidated = realloc(ctx->invalidated, sizeof(InvalidatedVar) * ctx->invCap);
    }
    ctx->invalidated[ctx->invCount].name = token.start;
    ctx->invalidated[ctx->invCount].length = token.length;
    ctx->invCount++;
}

static void emit(LowerCtx* ctx, IrInst* inst) {
    if (!ctx->head) {
        ctx->head = inst;
    } else {
        ctx->tail->next = inst;
    }
    ctx->tail = inst;
}

static IrValue lowerExpr(LowerCtx* ctx, AstNode* node) {
    if (!node) return (IrValue){.kind = IR_VAL_NONE};

    switch (node->kind) {
        case AST_LITERAL: {
            if (node->data.literal.token.type == TOKEN_NUMBER) {
                return (IrValue){.kind = IR_VAL_CONST, .as.intVal = atoi(node->data.literal.token.start)};
            }
            if (node->data.literal.token.type == TOKEN_STRING) {
                return (IrValue){.kind = IR_VAL_STR, .as.token = node->data.literal.token};
            }
            if (node->data.literal.token.type == TOKEN_IDENTIFIER) {
                if (isInvalidated(ctx, node->data.literal.token)) {
                    fprintf(stderr, "Semantic Error at line %d: Use of moved variable '%.*s'.\n",
                            node->data.literal.token.line,
                            node->data.literal.token.length,
                            node->data.literal.token.start);
                }
            }
            return (IrValue){.kind = IR_VAL_VAR, .as.token = node->data.literal.token};
        }
        case AST_BINARY_EXPR: {
            IrValue lhs = lowerExpr(ctx, node->data.binaryExpr.left);
            IrValue rhs = lowerExpr(ctx, node->data.binaryExpr.right);
            IrValue dest = {.kind = IR_VAL_TEMP, .as.tempId = ctx->tempCount++};
            
            IrInst* inst = calloc(1, sizeof(IrInst));
            switch (node->data.binaryExpr.op.type) {
                case TOKEN_PLUS:    inst->op = IR_OP_ADD; break;
                case TOKEN_MINUS:   inst->op = IR_OP_SUB; break;
                case TOKEN_STAR:    inst->op = IR_OP_MUL; break;
                case TOKEN_SLASH:   inst->op = IR_OP_DIV; break;
                case TOKEN_PERCENT: inst->op = IR_OP_DIV; break; // Note: IR_OP_MOD could be added
                default:            inst->op = IR_OP_ADD; break;
            }
            inst->dest = dest;
            inst->src1 = lhs;
            inst->src2 = rhs;
            emit(ctx, inst);
            return dest;
        }
        case AST_UNARY_EXPR: {
            IrValue val = lowerExpr(ctx, node->data.unaryExpr.right);
            if (node->data.unaryExpr.op.type == TOKEN_AT) {
                if (val.kind == IR_VAL_VAR) {
                    invalidate(ctx, val.as.token);
                    IrInst* inst = calloc(1, sizeof(IrInst));
                    inst->op = IR_OP_INVALIDATE;
                    inst->src1 = val;
                    emit(ctx, inst);
                }
            }
            return val;
        }
        case AST_CALL_EXPR: {
            IrValue callee = lowerExpr(ctx, node->data.callExpr.callee);
            
            int count = 0;
            AstNode* arg = node->data.callExpr.arguments;
            while (arg) { count++; arg = arg->next; }
            
            IrArg* args = count > 0 ? calloc(count, sizeof(IrArg)) : NULL;
            arg = node->data.callExpr.arguments;
            for (int i = 0; i < count; i++) {
                args[i].access = (arg->kind == AST_UNARY_EXPR && arg->data.unaryExpr.op.type == TOKEN_AT) 
                                 ? IR_ACCESS_MOVE : IR_ACCESS_DIRECT;
                args[i].value = lowerExpr(ctx, arg);
                arg = arg->next;
            }
            
            IrValue dest = {.kind = IR_VAL_TEMP, .as.tempId = ctx->tempCount++};
            IrInst* inst = calloc(1, sizeof(IrInst));
            inst->op = node->data.callExpr.isAsync ? IR_OP_SPAWN : IR_OP_CALL;
            inst->dest = dest;
            inst->src1 = callee;
            inst->argCount = count;
            inst->args = args;
            emit(ctx, inst);
            return dest;
        }
        case AST_INDEX_EXPR: {
            IrValue arr = lowerExpr(ctx, node->data.indexExpr.left);
            IrValue idx = lowerExpr(ctx, node->data.indexExpr.index);
            
            IrInst* check = calloc(1, sizeof(IrInst));
            check->op = IR_OP_BOUNDS_CHECK;
            check->src1 = arr;
            check->src2 = idx;
            emit(ctx, check);
            
            return arr; // Simplified access
        }
        default: return (IrValue){.kind = IR_VAL_NONE};
    }
}

static void lowerStmt(LowerCtx* ctx, AstNode* node) {
    if (!node) return;
    switch (node->kind) {
        case AST_VAR_DECL: {
            if (node->data.varDecl.value) {
                IrValue val = lowerExpr(ctx, node->data.varDecl.value);
                IrInst* inst = calloc(1, sizeof(IrInst));
                inst->op = IR_OP_MOVE;
                inst->dest = (IrValue){.kind = IR_VAL_VAR, .as.token = node->data.varDecl.name};
                inst->src1 = val;
                emit(ctx, inst);
            }
            break;
        }
        case AST_RET_STMT: {
            IrValue val = lowerExpr(ctx, node->data.retStmt.value);
            IrInst* inst = calloc(1, sizeof(IrInst));
            inst->op = IR_OP_RET;
            inst->src1 = val;
            emit(ctx, inst);
            break;
        }
        case AST_EXPR_STMT:
            lowerExpr(ctx, node->data.exprStmt.expression);
            break;
        case AST_BLOCK: {
            AstNode* stmt = node->data.block.statements;
            while (stmt) {
                lowerStmt(ctx, stmt);
                stmt = stmt->next;
            }
            break;
        }
        default: break;
    }
}

IrModule* lowerAst(AstNode* program) {
    IrModule* module = calloc(1, sizeof(IrModule));
    AstNode* decl = program->data.program.declarations;
    IrRoutine* rutTail = NULL;

    while (decl) {
        if (decl->kind == AST_RUT_DECL) {
            LowerCtx ctx = {0};
            lowerStmt(&ctx, decl->data.rutDecl.body);
            
            IrRoutine* rut = calloc(1, sizeof(IrRoutine));
            rut->name = decl->data.rutDecl.name;
            rut->body = ctx.head;
            
            if (!module->routines) {
                module->routines = rut;
            } else {
                rutTail->next = rut;
            }
            rutTail = rut;
            if (ctx.invalidated) free(ctx.invalidated);
        }
        decl = decl->next;
    }
    return module;
}