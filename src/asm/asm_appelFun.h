#ifndef ASM_APPELFUN_H
#define ASM_APPELFUN_H


void write_appelFun_instr(itab_t itab, Node* nodeAppelFun);

// todo
void traduit_appelFun_expr(JumpBool* jumpBool, itab_t itab, Node* nodeAppelFun, Operande_et_Type o_t);
 
#endif