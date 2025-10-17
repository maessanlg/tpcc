#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>

#include "tree.h"
#include "label.h"
#include "table_symbole.h"
#include "asm_expr.h"
#include "to_asm_utils.h"
#include "eval_utils.h"

extern FILE* out_asm;
extern const Registres_t param_registers[];



// voir s'il est important de bien mettre les registre dans l'espace avec des movsx ou si osef, et pour les autres, on les push juste, peut-être qu'on va devoir faire un cast jsp encore
static void traduit_args_aux(itab_t itab, Symbol* funSym, Node* nodeArgs, int i_arg, int* nb_args){

    if (!nodeArgs){
        // garder la pile aligner 
        // iarg - 6 = nombre d'argument sur la pile
        // congrue à 1 -> pile désalignée  -> on va push 0 pour conserver l'alignement
        // congrue à 0 -> pile tjrs aligné
        // congrue à -1-> moins de 6 param -> no problemo  
        // les indices commencent à 0 donc inverser les 0 et les 1 sur les 3 lignes du dessus
        int alignement = (i_arg - 6) % 2; 
        *nb_args = (i_arg - 6 > 0) ? i_arg-6+alignement : 0 ;
        if (*nb_args > 0){
            fprintf(out_asm, NT";pour conserver l'alignement");
            fprintf(out_asm, NT"push   0");
        }
        return;
    }

    traduit_args_aux(itab, funSym, nodeArgs->nextSibling, i_arg+1, nb_args);

    if (i_arg < 6) {
        Type_t type_param = getSymbolType(getSymParamI(funSym, i_arg));
        Operande_et_Type dest_arg = creat_operande_registre_t(param_registers[i_arg], type_param);
        write_expr(NULL, itab, nodeArgs, dest_arg);
    }
    else {
        Operande_et_Type dest_arg = operande_none();
        write_expr(NULL, itab, nodeArgs, dest_arg);
    }
}


// on fait une fonction récursive par facilitée
// renvoie le nombre de 8octets réservés pour les args 
static int traduit_args(itab_t itab, Symbol* funSym, Node* nodeArgs){
    assert(nodeArgs->label == Arguments);
    int nb_args;
    traduit_args_aux(itab, funSym, FIRSTCHILD(nodeArgs), 0, &nb_args);
    return nb_args;
}

void write_appelFun_instr(itab_t itab, Node* nodeAppelFun){
    // des registre volatile utilisés ?? 

    // alligner la pile
    fprintf(out_asm, 
        NT";aligne la pile"
        NT"mov r11, rsp"
        NT"sub rsp, 8"
        NT"and rsp, -16"
        NT"mov qword [rsp], r11"
        );
    // getSymParamI
    Symbol* funSym = getFunSymbol(FIRSTCHILD(nodeAppelFun)->string); 
    int nb_args_mem = traduit_args(itab, funSym, SECONDCHILD(nodeAppelFun));

    // call
    fprintf(out_asm, 
        NT"call fct_%s", FIRSTCHILD(nodeAppelFun)->string);
    fprintf(out_asm, NT"; nettoyer la pile des args"
        NT"add rsp, %d", nb_args_mem * 8);
    fprintf(out_asm, 
        NT";retablir le ptr de pile"
        NT"pop rsp");

}

// todo
void traduit_appelFun_expr(JumpBool* jumpBool, itab_t itab, Node* nodeAppelFun, Operande_et_Type o_t){
    assert (nodeAppelFun->label == AppelFonction);


    write_appelFun_instr(itab, nodeAppelFun);
    // il va peut-être falloir pop rax avant 
    // peut-être faire un movsx rax rax pour le cast et ensuite un push
    Symbol* funSym = getFunSymbol(FIRSTCHILD(nodeAppelFun)->string); 
    Type_t  type_fun = getSymbolType(funSym);

    store_or_jump(jumpBool, o_t, creat_operande_registre_t(RAX, type_fun));
    // mov_if_dest_else_push(o_t, creat_operande_registre_t(RAX, type_fun));

    // des registre à restaurer ?

}