#include <stdlib.h>
#include "lower.h"

typedef struct {
    int tempCount;
    IrInst* head;
    IrInst* tail;
} LowerCtx;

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
            return (IrValue){.kind = IR_VAL_VAR, .as.token = node->data.literal.token};
        }
        case AST_BINARY_EXPR: {
            IrValue lhs = lowerExpr(ctx, node->data.binaryExpr.left);
            IrValue rhs = lowerExpr(ctx, node->data.binaryExpr.right);
            IrValue dest = {.kind = IR_VAL_TEMP, .as.tempId = ctx->tempCount++};
            
            IrInst* inst = calloc(1, sizeof(IrInst));
            inst->op = IR_OP_ADD; // Simplified for this example
            inst->dest = dest;
            inst->src1 = lhs;
            inst->src2 = rhs;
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
        }
        decl = decl->next;
    }
    return module;
}