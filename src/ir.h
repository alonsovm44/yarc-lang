#ifndef YARC_IR_H
#define YARC_IR_H

#include "token.h"
#include <stdio.h>

typedef enum {
    IR_VAL_VAR,
    IR_VAL_CONST,
    IR_VAL_TEMP,
    IR_VAL_STR,
    IR_VAL_NONE
} IrValueKind;

typedef struct {
    IrValueKind kind;
    union {
        Token token;
        int intVal;
        int tempId;
    } as;
} IrValue;

typedef enum {
    IR_ACCESS_DIRECT,
    IR_ACCESS_REF,
    IR_ACCESS_DEREF,
    IR_ACCESS_MOVE // For @ownership transfer
} IrAccess;

typedef struct {
    IrValue value;
    IrAccess access;
} IrArg;

typedef enum {
    IR_OP_MOVE,
    IR_OP_INVALIDATE,
    IR_OP_CALL,
    IR_OP_SPAWN,
    IR_OP_BOUNDS_CHECK,
    IR_OP_ADD, IR_OP_SUB, IR_OP_MUL, IR_OP_DIV,
    IR_OP_RET,
    IR_OP_LABEL,
    IR_OP_JUMP,
    IR_OP_JUMP_IF
} IrOp;

typedef struct IrInst {
    IrOp op;
    IrValue dest;
    IrValue src1;
    IrValue src2;
    
    // For calls/spawn
    int argCount;
    IrArg* args;
    
    struct IrInst* next;
} IrInst;

typedef struct IrRoutine {
    Token name;
    IrInst* body;
    struct IrRoutine* next;
} IrRoutine;

typedef struct {
    IrRoutine* routines;
} IrModule;

void printIr(IrModule* module, FILE* out);
void freeIr(IrModule* module);

#endif