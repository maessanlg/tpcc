#ifndef EVAL_UTILS_H
#define EVAL_UTILS_H

#include <stdint.h>

#include "tree.h"
#include "to_asm_utils.h"


typedef enum {
    BOOL_OR,
    BOOL_AND,
    BOOL_NOT,
    BOOL_RELOP
} Type_expr_bool;


typedef struct {
    __uint64_t jmpTrue;
    __uint64_t jmpFalse;
    __uint64_t jmpEnd;       // temporaire : voir si c'est necessaire pour la suite
    bool is4Branchement;
} JumpBool;

void setJumpBool(const JumpBool* const jumpBoolParent, JumpBool* jumpBoolChild, Type_expr_bool type, int nChild );

__uint64_t get_etiquette_number(void);
bool is4Branchement(const JumpBool* const jmpBool);

int setTypeExpr(Type_expr_bool*, Node*);

void cpyJumpBool(JumpBool* dest, const JumpBool* src);
void initJumpBool(JumpBool* dest);

void store_or_jump(JumpBool*, Operande_et_Type dest, Operande_et_Type src);

#endif