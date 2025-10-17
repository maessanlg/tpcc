/* table_symbole.h */
#ifndef TABLE_SYMBOLE_H
#define TABLE_SYMBOLE_H

#include "symbole.h"
#include "table_sym_utils.h"
#include "exit_status.h"
#include "tree.h"


#define MAX_SEAUX 100

#define TYPETOSTRING(type) ((type==TYPE_CHAR)? "char":((type==TYPE_INT)? "int":"void"))


typedef struct TableSymbols  TableSymbols;
typedef struct symbole  Symbol;


Exit_status construitTables(Node* root);
void freeTables();

Symbol* getFunSymbol(const char *const name);
Symbol* getSymbolInScope(itab_t itab, const char *const name);
int get_sizeAllocated(itab_t itab);

itab_t getIndexFuctionById(const char* const id);
Type_t lookupVariable(itab_t, const char *const name);


void affiche_tabs(void);


#endif

