#ifndef YARC_CODEGEN_C_H
#define YARC_CODEGEN_C_H

#include "ast.h"
#include <stdio.h>

void generateC(AstNode* node, FILE* out);

#endif