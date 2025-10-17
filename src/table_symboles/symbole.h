#ifndef SYMBOLE_H
#define SYMBOLE_H

#include "table_sym_utils.h"

#define MAX_PARAM 128


typedef struct symbole Symbol;


Symbol* getSymParamI(const Symbol* const symFun, int iParam);

void affiche_symbol(const Symbol* const s, int scope);



void setAllocType(Symbol* const, Scope_t);

Alloc_type getAllocType(const Symbol* const);

// idée pour plus tard : 
/*
une solus pour ne pas faire plein d'alloc :
pdt la création de l'arbre, dès qu'on voit un ident, on incr un compteur : on obtient le nombre d'identificateur et donc de symbole ; faire une seule alloc de cette taille et ctt 
*/  
Symbol* getNewSymbol(void);
void freeSymbol(Symbol** s);

void set_symbol(Symbol* s, const char*  id, Type_t type);
int isFunction(Symbol* s);
int isVariable(Symbol* s);
Type_t getSymbolType(Symbol* s);

itab_t getFunIdTable(Symbol* s);

void setSymIFunction(Symbol* s, itab_t i_function);

const char* getNameSymbol(Symbol* s);

void setSymFlagStatic(Symbol* s, int is_static);
Symbol** getParam(Symbol* s);

void setSymParamI(Symbol* symFun, int iParam, Symbol* param);

void set_symbol_withAdresse(Symbol* s, char* id, Type_t type, int* adresse, Alloc_type alloc_type);
void setRelativeAdresse(Symbol* const symbole, int nouvelle_adr);
int getAdresseRelative(const Symbol* const symbole);

Type_t lookupParamByIndex(const Symbol *const funSymbol, int i_param);

#endif