#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "to_asm_utils.h"
#include "symbole.h"



extern FILE* out_asm;

// const char *const registres_1octet[]  = {"dil", "sil", "dl" , "cl" , "r8b", "r8b", NULL};
// const char *const registres_4octets[] = {"edi", "esi", "edx", "ecx", "r8d", "r9d", NULL};

const Registres_t param_registers[] = {RDI, RSI, RDX, RCX, R8, R9, NONE_REGISTER}; 


// https://www.cs.uaf.edu/2017/fall/cs301/reference/x86_64.html

// c'est fait manuellement, donc il peut y avoir des erreurs
const struct registers_dw_b list_registers[] = {
    {.qw = NULL ,.dw = NULL , .b = NULL},       // List_registers[0] = list_registers[NONE] = 0
    {.qw = "rax",.dw = "eax", .b = "al"},
    {.qw = "rcx",.dw = "ecx", .b = "cl"},
    {.qw = "rdx",.dw = "edx", .b = "dl"},
    {.qw = "rbp",.dw = "ebp", .b = "bpl"},
    {.qw = "rsi", .dw = "esi", .b = "sil"},
    {.qw = "rdi", .dw = "edi", .b = "dil"},
    {.qw = "r8" , .dw = "r8d" , .b = "r8b"},
    {.qw = "r9" , .dw = "r9d" , .b = "r9b"},
    {.qw = "r10", .dw = "r10d", .b = "r10b"},
    {.qw = "r11", .dw = "r11d", .b = "r11b"},
    {.qw = "r12", .dw = "r12d", .b = "r12b"},
    {.qw = "r13", .dw = "r13d", .b = "r13b"},
    {.qw = "r14", .dw = "r14d", .b = "r14b"},
    {.qw = "r15", .dw = "r15d", .b = "r15b"},
};


/*
union {
        Registres_t       registre;
        const char* const memory;       // on pourrait juste mettre un champ, mais c'est déja difficilement lisble, peut-être qu'on va faire un nouveau type
        const char* const constante;
    } operande;
*/
const char* const getConstante(Operande_et_Type o_t){
    assert(o_t.operandeType == CONSTANTE);
    return o_t.operande.constante;
}
const char* const getMemory(Operande_et_Type o_t){
    assert(o_t.operandeType == MEMORY);
    return o_t.operande.memory;
}

const char* getRegistreByType(Operande_et_Type registre_et_type){
    assert(registre_et_type.operandeType == REGISTRE);
    switch (registre_et_type.type){
        case TYPE_INT : return list_registers[registre_et_type.operande.registre].dw;
        case TYPE_CHAR: return list_registers[registre_et_type.operande.registre].b;
        default: assert(0); return NULL;
    }
}

const char* getOperandeStr(Operande_et_Type o_t){
    switch (o_t.operandeType){
        case REGISTRE : return getRegistreByType(o_t);
        case MEMORY   : return getMemory(o_t);
        case CONSTANTE: return getConstante(o_t);
        default: assert(0); return NULL;
    }
}



bool operande_is_none(Operande_et_Type o_t){
    return o_t.operandeType == NONE_OPERANDE;
}

Operande_et_Type operande_none(void){
    Operande_et_Type r_t = {.type = NONE, .operandeType = NONE_OPERANDE};
    return r_t;
}

Operande_et_Type creat_operande_registre_t(Registres_t r, Type_t t){
    Operande_et_Type r_t = {.type = t, .operandeType = REGISTRE, .operande = {.registre = r}};
    return r_t;
}

// attention, constante est souvent alloc auto
Operande_et_Type creat_operande_constante_t(const char* constante, Type_t t){
    Operande_et_Type r_t = {.type = t, .operandeType = CONSTANTE, .operande = {.constante = constante}};
    return r_t;
}

// attention, constante est souvent alloc auto
Operande_et_Type creat_operande_memory_t(const char* mem, Type_t t){
    Operande_et_Type r_t = {.type = t, .operandeType = MEMORY, .operande = {.memory = mem}};
    return r_t;
}

Operande_et_Type creatOperandeRegistreInt(Registres_t r){
    Operande_et_Type r_t = {.type = TYPE_INT, .operandeType = REGISTRE, .operande = {.registre = r} };
    return r_t;
}

/*
On va dire que 
*/
bool equal(Operande_et_Type a, Operande_et_Type b){

    if (MEMORY == b.operandeType && MEMORY == a.operandeType)
        return true; 

    if (a.type == b.type && a.operandeType == b.operandeType) {
        switch (a.operandeType){
            case REGISTRE : return a.operande.registre == b.operande.registre;
            case MEMORY   : return true;
            default       : assert(0); // fprintf(stderr, "%s %s\n", a.operande.memory, b.operande.memory);
        }
    }
    return false;
}

void pushOperande(Operande_et_Type a){
    switch (a.operandeType){
        case CONSTANTE : fprintf(out_asm, NT"push  %s", a.operande.constante); return;
        case REGISTRE  : fprintf(out_asm, NT"push  %s", list_registers[a.operande.registre].qw); return;
        default : assert(0);
    }
}

void setSizeOperande(Operande_et_Type* a, Type_t new_type){
    assert (1);

    a->type = new_type;
    // if (a->type == new_type)
        // return;
    // if (a->operandeType == REGISTRE){
    //     a->operande.
    // }
}




const char* const getSpeTaille(Type_t type){
    static const char *const speTaille[] = {
                "byte", "dword"
    };
    switch (type){
        case TYPE_CHAR : return speTaille[0];
        case TYPE_INT  : return speTaille[1];
        default        : assert(0); return NULL;
    }
}


const char* const getBaseAlloc(const Symbol *const symbole){

    static const char *const base_auto = "rbp";
    static const char *const base_stat = BASE_STATIQUE;

    switch (getAllocType(symbole)){
        case AUTOMATIQUE : return base_auto;
        case STATIQUE    : return base_stat;
    }
    return NULL;
}





// ira potentiellement dans utils 
void mov_if_dest_else_push(Operande_et_Type o_t_dest, Operande_et_Type o_t_src){//, Type_t type){                        
    assert(o_t_dest.operandeType != CONSTANTE);

    if (equal(o_t_dest, o_t_src)){
        if (o_t_dest.operandeType == MEMORY){
            // on va passer par RAX, on pourrait passer pas la mem pour être plus safe
            Operande_et_Type tmp = creat_operande_registre_t(RAX, o_t_dest.type); 
            mov_if_dest_else_push(tmp, o_t_src);
            mov_if_dest_else_push(o_t_dest, tmp);
        }
        return;
    }

    if (operande_is_none(o_t_dest)){
        pushOperande(o_t_src);
        // fprintf(out_asm, NT"push  %s", getOperandeStr(o_t_src));
        return;
    }                  
        
    Type_t type_src  = o_t_src.type;
    Type_t type_dest = o_t_dest.type;
    bool speTailleNeeded;

    const char *movInstr;
    if (type_src <  type_dest && o_t_src.operandeType != CONSTANTE){
        if (o_t_dest.operandeType == MEMORY){
            // on va passer par RAX, on pourrait passer pas la mem pour être plus safe
            Operande_et_Type tmp = creat_operande_registre_t(RCX, o_t_dest.type); 
            mov_if_dest_else_push(tmp, o_t_src);
            mov_if_dest_else_push(o_t_dest, tmp);
            return;
        }
        else {
            movInstr = "movsx";
            speTailleNeeded = 1;
        }
    }
    else {
        speTailleNeeded = 0;
        movInstr = "mov";
        // au cas ou mov byte, dword
        setSizeOperande(&o_t_src, o_t_dest.type);
    }

    fprintf(out_asm, NT"%5s", movInstr);                                                       

    Operande_et_Type o_t_lst[]     = {o_t_dest, o_t_src};
    const char* const separateur[] = {",", ""}; // on pourrait aussi bien mettre des char
    for (int i = 0; i < 2; i ++){
        Operande_et_Type o_t = o_t_lst[i];
        const char *speTaille   = (o_t.operandeType == MEMORY || speTailleNeeded)? getSpeTaille(o_t.type):"" ; // speTailleNeeded
        const char *operandeStr = getOperandeStr(o_t);
        // //fprintf(stderr, "type %d spe taille %s %s %d\n", o_t_lst[i].type, speTaille, operandeStr, o_t.operandeType);

        fprintf(out_asm, " %s %s %s", speTaille, operandeStr, separateur[i]);
    }
} 