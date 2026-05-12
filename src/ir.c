#include <stdlib.h>
#include <string.h>
#include "ir.h"

static void printValue(IrValue val, FILE* out) {
    switch (val.kind) {
        case IR_VAL_VAR: fprintf(out, "%.*s", val.as.token.length, val.as.token.start); break;
        case IR_VAL_CONST: fprintf(out, "%d", val.as.intVal); break;
        case IR_VAL_TEMP: fprintf(out, "t%d", val.as.tempId); break;
        case IR_VAL_STR: fprintf(out, "\"str\""); break;
        case IR_VAL_NONE: fprintf(out, "_"); break;
    }
}

void printIr(IrModule* module, FILE* out) {
    IrRoutine* rut = module->routines;
    while (rut) {
        fprintf(out, "ROUTINE %.*s:\n", rut->name.length, rut->name.start);
        IrInst* inst = rut->body;
        while (inst) {
            fprintf(out, "  ");
            switch (inst->op) {
                case IR_OP_MOVE: 
                    printValue(inst->src1, out); fprintf(out, " -> "); printValue(inst->dest, out);
                    break;
                case IR_OP_INVALIDATE:
                    fprintf(out, "INVALIDATE "); printValue(inst->src1, out);
                    break;
                case IR_OP_BOUNDS_CHECK:
                    fprintf(out, "BOUNDS_CHECK "); printValue(inst->src1, out); 
                    fprintf(out, " ["); printValue(inst->src2, out); fprintf(out, "]");
                    break;
                case IR_OP_CALL:
                case IR_OP_SPAWN:
                    fprintf(out, "%s ", inst->op == IR_OP_CALL ? "CALL" : "SPAWN");
                    printValue(inst->src1, out); fprintf(out, "(");
                    for (int i = 0; i < inst->argCount; i++) {
                        if (inst->args[i].access == IR_ACCESS_REF) fprintf(out, "&");
                        if (inst->args[i].access == IR_ACCESS_DEREF) fprintf(out, "*");
                        if (inst->args[i].access == IR_ACCESS_MOVE) fprintf(out, "@");
                        printValue(inst->args[i].value, out);
                        if (i < inst->argCount - 1) fprintf(out, ", ");
                    }
                    fprintf(out, ") -> "); printValue(inst->dest, out);
                    break;
                case IR_OP_RET:
                    fprintf(out, "RET "); printValue(inst->src1, out);
                    break;
                case IR_OP_ADD:
                    fprintf(out, "ADD "); printValue(inst->src1, out); fprintf(out, ", ");
                    printValue(inst->src2, out); fprintf(out, " -> "); printValue(inst->dest, out);
                    break;
                default: fprintf(out, "UNKNOWN_OP"); break;
            }
            fprintf(out, "\n");
            inst = inst->next;
        }
        fprintf(out, "\n");
        rut = rut->next;
    }
}

void freeIr(IrModule* module) {
    IrRoutine* rut = module->routines;
    while (rut) {
        IrInst* inst = rut->body;
        while (inst) {
            IrInst* next = inst->next;
            if (inst->args) free(inst->args);
            free(inst);
            inst = next;
        }
        IrRoutine* nextRut = rut->next;
        free(rut);
        rut = nextRut;
    }
}