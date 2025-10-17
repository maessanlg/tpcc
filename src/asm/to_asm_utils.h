#ifndef TO_ASM_UTILS_H
#define TO_ASM_UTILS_H

#include <stdlib.h>
#include <stdbool.h>

#include "symbole.h"

#define MAX_SIZE_ETIQUETTE


#define NT "\n\t"
#define N "\n"
#define NN "\n"


#define BASE_STATIQUE "ma_base_statique"


// pour l'instant ca ne sert à rien, mais jspr lui trouver une utilisté soon
typedef enum {
    // j'ai mis ca pour pouvoir itérer trqllement sur une liste de registre, mais peut-etre que ca va dégager. 
    // en tout cas, si ca part, il faut aussi fair partir list_registers[0]
    NONE_REGISTER,
    RAX,
    RCX,
    RDX,
    RBP, // non vol
    RSI, 
    RDI, 
    R8,
    R9,
    R10,
    R11,
    R12, // non vol
    R13, // non vol
    R14, // non vol
    R15  // non vol
} Registres_t;


struct registers_dw_b {
    const char* const qw;
    const char* const dw;
    const char* const b;   
};

typedef enum {
    NONE_OPERANDE,
    REGISTRE,
    MEMORY, 
    CONSTANTE
} Operande_t;

typedef struct {
    Operande_t operandeType;
    union {
        Registres_t       registre;
        const char* const memory;       // on pourrait juste mettre un champ, mais c'est déja difficilement lisble, peut-être qu'on va faire un nouveau type
        const char* const constante;
    } operande;
    Type_t      type;
} Operande_et_Type;


typedef struct {
    int true_saut;
    int false_saut;
}  Sauts;


const char* const getConstante(Operande_et_Type o_t);
const char* const getMemory(Operande_et_Type o_t);
const char* getRegistreByType(Operande_et_Type registre_et_type);


const char* getOperandeStr(Operande_et_Type o_t);


bool operande_is_none(Operande_et_Type o_t);
Operande_et_Type operande_none(void);
void setSizeOperande(Operande_et_Type* a, Type_t new_type);
Operande_et_Type creat_operande_memory_t(const char* mem, Type_t t);
Operande_et_Type creat_operande_constante_t(const char* constante, Type_t t);
Operande_et_Type creat_operande_registre_t(Registres_t r, Type_t t);
Operande_et_Type creatOperandeRegistreInt(Registres_t r);
void pushOperande(Operande_et_Type a);

const char* const getSpeTaille(Type_t type);

/// renvoie la base des adresses en fonction du type d'allocation du symbol
const char* const getBaseAlloc(const Symbol *const symbole);


bool equal(Operande_et_Type, Operande_et_Type);

void mov_if_dest_else_push(Operande_et_Type o_d_dest, Operande_et_Type o_d_src);                   

#endif