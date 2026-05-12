#ifndef YARC_LOWER_H
#define YARC_LOWER_H

#include "ast.h"
#include "ir.h"

IrModule* lowerAst(AstNode* program);

#endif