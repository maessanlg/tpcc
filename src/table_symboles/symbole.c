#include <stdlib.h>
#include <assert.h>
#include <stdio.h>

#include "symbole.h"
#include "table_sym_utils.h"


struct symbole {  
    struct symbole* param[MAX_PARAM]; // utile si symbole est function  // pointeur vers les symboles en parametre -> ne pas libérer
    // DOIT POUVOIR ETRE NULL
    const char* name;                       // necessaire                     // NE PAS LIBERER :  non alloué, pointeur vers le name alloué dans un node
    int rel_adr;                      // necessaire
    Type_t type;                      // necessaire 
    char i_function;                  // utile si symbole est gloabal      //si fonction: index de sa table des symboles; sinon: -1
    int is_static:1;                  // utile si symbole est local             
    Alloc_type alloc_type;            // peut sembler lourd, mais facilite la manipulation
};


void setAllocType(Symbol* const s, Scope_t scope){
    switch (scope){
        case GLOBAL: s->alloc_type = STATIQUE; break;
        case LOCAL: 
            if (s->is_static)
                s->alloc_type = STATIQUE;
            else
                s->alloc_type = AUTOMATIQUE;
        }
}

Alloc_type getAllocType(const Symbol* const s){
    return s->alloc_type;
}


Symbol* getNewSymbol(void){
    return malloc (sizeof(Symbol));
}

void freeSymbol(Symbol** s){
    assert(*s);
    free(*s);
    *s = NULL;
}

// verif 
// changement symbole.h
void set_symbol(Symbol* s, const char*  id, Type_t type){
// void set_symbol(Symbol* s, char* id, Type_t type){
    Symbol new = {.name = id, .is_static = 0, .type = type,
                    .rel_adr = 0,
                    .param = {NULL}, .i_function = -1};
    *s = new;
}

void set_symbol_withAdresse(Symbol* s, char* id, Type_t type, int* last_adresse_alloc, Alloc_type alloc_type){

    if (alloc_type == AUTOMATIQUE)
        *last_adresse_alloc -= type;  

    Symbol new = {.name = id, .is_static = 0, .type = type,
                    .rel_adr = *last_adresse_alloc,
                    .param = {NULL}, .i_function = -1};
    
    if (alloc_type == STATIQUE)
        *last_adresse_alloc += type;

    
        
    *s = new;
}


int isFunction(Symbol* s){
    assert(s);
    return s->i_function != -1;
}

int isVariable(Symbol* s){
    assert(s);
    return s->i_function == -1;
}


Type_t getSymbolType(Symbol* s){
    assert(s);

    return s->type;
}

itab_t getFunIdTable(Symbol* s){
    assert (s);
    return s->i_function;
}

void setSymIFunction(Symbol* s, itab_t i_function){
    s->i_function = i_function;
}

const char* getNameSymbol(Symbol* s){
    assert(s);
    return s->name;
}

void setSymFlagStatic(Symbol* s, int is_static){
    s->is_static = is_static;
}

Symbol** getParam(Symbol* s){
    return s->param;
}

void setSymParamI(Symbol* symFun, int iParam, Symbol* param){
    symFun->param[iParam] = param;
}

Symbol* getSymParamI(const Symbol* const symFun, int iParam){
    return symFun->param[iParam];
}

void setRelativeAdresse(Symbol* const symbole, int nouvelle_adr){
    symbole->rel_adr = nouvelle_adr;
}

int getAdresseRelative(const Symbol* const symbole){
    return symbole->rel_adr;
}


void affiche_symbol(const Symbol* const s, int scope){

    if (scope != 0)
        printf("%-15s ", (s->is_static)? "statique" : "automatique");

    printf("%s ", (s->type == TYPE_INT)? "int" : ((s->type == TYPE_CHAR) ? "char" : "void"));
    printf("%s ", s->name);

    if (s->i_function != -1){
        printf("\nmes paramètres : \n");
        for (int i = 0; s->param[i]; i++){
            affiche_symbol(s->param[i], scope);
        }

    }
    else {
        printf (" | adr relative : %d", s->rel_adr);
    }

    printf("\n");
}

Type_t lookupParamByIndex(const Symbol *const funSymbol, int i_param){
    assert(funSymbol);
    assert(i_param > -1 && i_param < 128);

    Symbol *param = getSymParamI(funSymbol, i_param);
    return (param)? getSymbolType(param): TYPE_VOID; 
}
