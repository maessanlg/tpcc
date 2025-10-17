#include <stdint.h>
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include "eval_utils.h"
#include "tree.h"
#include "to_asm_utils.h"


extern FILE* out_asm;


__uint64_t get_etiquette_number(void){
    static __uint64_t compteur;  
    return compteur++;
}


// Pour comprendre, voir cours eval paresseuse slide 17 + exemples
void setJumpBool(const JumpBool* const jumpBoolParent, JumpBool* jumpBoolChild, Type_expr_bool type, int nChild ){
    assert (jumpBoolChild && jumpBoolParent);

    jumpBoolChild->is4Branchement = jumpBoolParent->is4Branchement;
    jumpBoolChild->jmpEnd = jumpBoolParent->jmpEnd;
    // il ya bcp de ligne qui se ressemble : attention aux errs
    switch (type){
        case BOOL_OR    : 
            jumpBoolChild->jmpTrue =   jumpBoolParent->jmpTrue;
            if (nChild == 0) // Si fst child
                jumpBoolChild->jmpFalse =  get_etiquette_number();
            else 
                jumpBoolChild->jmpFalse =  jumpBoolParent->jmpFalse;
            break;
        case BOOL_AND   : 
            jumpBoolChild->jmpFalse =   jumpBoolParent->jmpFalse;
            if (nChild == 0) // Si fst child
                jumpBoolChild->jmpTrue =  get_etiquette_number();
            else 
                jumpBoolChild->jmpTrue =  jumpBoolParent->jmpTrue;
            break;
        case BOOL_NOT   : 
            jumpBoolChild->jmpFalse = jumpBoolParent->jmpTrue;
            jumpBoolChild->jmpTrue  = jumpBoolParent->jmpFalse;
            break;
        case BOOL_RELOP : break;
    }
}

bool is4Branchement(const JumpBool* const jmpBool){
    return jmpBool->is4Branchement;
}

// renvoie 1 si on est dans une expre bool, 0 sinn
int setTypeExpr(Type_expr_bool* typeExpr, Node* expr){

    switch (expr->label){
        case (Num):          
        case (Character):    
        case (Ident):        
        case (AppelFonction): 
        case (Binary):  
            return 0;

        case (And):         *typeExpr = BOOL_AND   ; break;
        case (Or):          *typeExpr = BOOL_OR    ; break;

        case (Order): 
        case (Eq):          *typeExpr = BOOL_RELOP ; break;
    
        case (Unary):
            if (expr->byte == '!')
                            *typeExpr = BOOL_NOT;
            else 
                return 0;
            break;
        
        default:              assert(0);
    }
    return 1;
}


void cpyJumpBool(JumpBool* dest, const JumpBool* src){
    dest->jmpTrue = src->jmpTrue;
    dest->jmpFalse  = src->jmpFalse;
    // fprintf(stderr,"\nje suis dans la fonction qui copy : %ld %ld\n", src->jmpFalse, dest->jmpFalse);
    dest->is4Branchement = src->is4Branchement;
    dest->jmpEnd = src->jmpEnd;
}

void initJumpBool(JumpBool* dest){
    // fprintf(stderr, "init\n");
    dest->jmpTrue = get_etiquette_number();
    dest->jmpFalse  = get_etiquette_number();
    dest->jmpEnd = get_etiquette_number();
    dest->is4Branchement = false;
}



// corriger ca plus tard
void store_or_jump(JumpBool* jumpBool, Operande_et_Type dest, Operande_et_Type src){
    if (jumpBool){
        if (src.operandeType == CONSTANTE){
            Operande_et_Type dest_tmp = creat_operande_registre_t(RAX, src.type);
            mov_if_dest_else_push(dest_tmp, src);                    
            fprintf(out_asm, NT"cmp %s %s, 0", getSpeTaille(src.type), getOperandeStr(dest_tmp));
        }
        else {
            fprintf(out_asm, NT"cmp %s %s, 0", getSpeTaille(src.type), getOperandeStr(src));}
        fprintf(out_asm, NT"jne et%ld", jumpBool->jmpTrue);
        fprintf(out_asm, NT"jmp et%ld", jumpBool->jmpFalse);
    }
    else {
        mov_if_dest_else_push(dest, src);                    
    }
}