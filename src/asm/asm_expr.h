#ifndef ASM_EXPR_H
#define ASM_EXPR_H

#include "tree.h"
#include "symbole.h"
#include "to_asm_utils.h"
#include "eval_utils.h"

void write_expr(JumpBool*, itab_t itab, Node* expr, Operande_et_Type);
void traduit_appelFun(JumpBool* jumpBool, itab_t itab, Node* nodeAppelFun, Operande_et_Type o_t);
#endif