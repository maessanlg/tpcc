
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>


#include "symbole.h"
#include "table_symbole.h"
#include "table_sym_utils.h"
#include "erreur.h"
#include "exit_status.h"




//  mauavaise idée 
#define GLOBTAB   tablesSymbols.globalTable
#define LOCTAB(i) tablesSymbols.localTables[i]
#define MAXLOCTAB tablesSymbols.max // peut-être changer par LASTINDEX



// meme forme que dans semantique.c
#define VERIFIE_GOOD_STATUS(rval) \
                {                             \
                    Exit_status lval = rval;  \
                    if (lval == EXIT_NO_MEM)  \
                        fprintf(stderr, "On a essayé d'allouer dans une fonction qui suit %s\n", __func__); \
                    if (EXIT_GOOD != lval){   \
                        return lval ;         \
                    }                         \
                }    

#define VERIFIE_ALLOC_GOOD(alloc) \
                {                           \
                    if (!alloc){            \
                        fprintf(stderr, "Erreur d'alloc dans %s\n", __func__); \
                        return EXIT_NO_MEM; \
                    }                       \
                }                   
                

#define MAX_FUN 100


typedef struct seau_s {
  // doit pouvoir être NULL
  const char* name; // NE PAS LIBERER : non alloué, pointeur vers le name alloué dans un node
  Symbol* symbol;
  struct seau_s* nextSeau;
} *Seau;


typedef struct TableSymbols {
  Seau    tab[MAX_SEAUX];
  int     last_adresse_dispo;
  Scope_t scope;
} TableSymbols;


// mauvaise idée
// ne pas oublier de set last_adresse_donnee à -1 ou 0 jsp encore, ou positif s'il le faut
static struct {
  TableSymbols globalTable;
  TableSymbols localTables[MAX_FUN];
  int max;
} tablesSymbols = {
              .globalTable = {.tab = {NULL}, .scope = GLOBAL},
              .localTables = {{.tab = {NULL} }},
              .max         = 0
                  };


static Exit_status addBuiltins();
static Exit_status addBuiltin(char *id, Type_t returnVal, Type_t param[MAX_PARAM]);
static Exit_status creatFunctionSymbolTable(Node* root, TableSymbols *loctab);
static Exit_status addLocalVars(Node* root, TableSymbols *loctab);
static Exit_status addPrototype(Node* root, TableSymbols *loctab);
static Exit_status addParametre(Node* root, TableSymbols *localTable, Symbol* param[128]);
static Exit_status creatGlobalSymbolTable(Node* root);
static Exit_status addVar(Node* nodeById, TableSymbols *tab, Type_t type, int is_static);
static Exit_status addListVars(Node* root, TableSymbols *tab);
static Exit_status addSymbolIfAbs(Seau* newSeau, TableSymbols *tableSymbol, Symbol* symbol, Node* node_err);
static Exit_status initSeau(Seau* seau, Symbol* symbol, const char* name);

static int sameId(const Seau seau, const char *const name){
    assert(seau->name);
    return !strcmp(seau->name, name);
}


static Symbol* getSymbolById(const TableSymbols *const tableSymbols, const char *const name){
    int name_i = hashId(name);
    for (Seau s = tableSymbols->tab[name_i] ; s ; s = s->nextSeau)
        if (sameId(s, name))
            return s->symbol;
    return NULL;
}

Symbol* getSymbolInScope(itab_t itab, const char *const name){
    Symbol* s = NULL;
    if (itab != -1)
        s = getSymbolById(&LOCTAB(itab), name);
    if (s)
        return s;     
    return getSymbolById(&GLOBTAB, name);

}

Symbol* getFunSymbol(const char *const name){
    Symbol* fun = getSymbolById(&GLOBTAB, name);
    
    return (fun && isFunction(fun)) ? fun : NULL; 
}

int get_sizeAllocated(itab_t itab){
    assert(itab < 127);
    return LOCTAB(itab).last_adresse_dispo;
}

Type_t lookupVariable(itab_t itab, const char *const name){
    assert(itab != -1);
    assert(name);

    Symbol *s = getSymbolById(&LOCTAB(itab), name);
    if (!s){
        s = getSymbolById(&GLOBTAB, name);
    }
    return (s && isVariable(s)) ?getSymbolType(s) : NONE; // voir la cohérence dans l'exitance d'une variable NONE
}

itab_t getIndexFuctionById(const char* const id){
    Symbol *fun = getFunSymbol(id);
    return getFunIdTable(fun);
}


static Exit_status initSeau(Seau* newSeau, Symbol* symbol, const char* name){

    VERIFIE_ALLOC_GOOD((*newSeau = (Seau) malloc(sizeof(struct seau_s))))
    (*newSeau)->symbol = symbol;
    (*newSeau)->name = name;
    (*newSeau)->nextSeau = NULL;
    
    return EXIT_GOOD;
}

static void freeSeaux(Seau* s){

    assert(*s);

    while (*s){
        Seau tmp = (*s)->nextSeau;
        freeSymbol(&((*s)->symbol));
        free(*s);
        *s = tmp;
    }
}


/**
 * @retval NULL erreur d'alloc 
 */

static Exit_status addSymbolIfAbs(Seau* newSeau, TableSymbols *tableSymbol, Symbol* symbol, Node* node_err){
    
    Seau seau;
    if (!newSeau){
        newSeau = &seau;
    }

    const char* name = getNameSymbol(symbol);
    if (getSymbolById(tableSymbol, name)){
        printErr(Redeclaration, node_err);
        return EXIT_SEM_ERR;
    }
    int name_i = hashId(name);

    setAllocType(symbol, tableSymbol->scope);

    VERIFIE_GOOD_STATUS(initSeau(newSeau, symbol, name));

    (*newSeau)->nextSeau = tableSymbol->tab[name_i];
    tableSymbol->tab[name_i] = *newSeau;

    return EXIT_GOOD;

} 

// nouvelle fonction qui ajoute last_adresse
static Exit_status addVar(Node* nodeById, TableSymbols *tab, Type_t type, int is_static){

    char *id = nodeById->string;
    Symbol *s = getNewSymbol();
    VERIFIE_ALLOC_GOOD(s)

    if (is_static || tab->scope == GLOBAL)
        set_symbol_withAdresse(s, id, type, &(GLOBTAB.last_adresse_dispo), STATIQUE);
    else 
        set_symbol_withAdresse(s, id, type, &(tab->last_adresse_dispo), AUTOMATIQUE);


    setSymFlagStatic(s, is_static); 
    VERIFIE_GOOD_STATUS(addSymbolIfAbs(NULL, tab, s, nodeById));

    return EXIT_GOOD;
}

static Exit_status addListVars(Node* root, TableSymbols *tab){

    assert(root);
    assert(root->label == DeclVarsGlobal || root->label == StaticLocal || root->label == Local);

    int is_static = (root->label == StaticLocal)? 1 : 0;

    for (Node* nodeByType_t = root->firstChild ; nodeByType_t ; nodeByType_t = nodeByType_t->nextSibling){
        Type_t type =  strToType(nodeByType_t->string);

        for (Node* nodeById = nodeByType_t->firstChild ; nodeById ; nodeById = nodeById->nextSibling){
            VERIFIE_GOOD_STATUS(addVar(nodeById, tab, type, is_static));
            
        }
    }
    return EXIT_GOOD;
}


static Exit_status creatGlobalSymbolTable(Node* root){
    assert(root);
    assert(root->label == DeclVarsGlobal);

    GLOBTAB.last_adresse_dispo = 0;
    VERIFIE_GOOD_STATUS(addListVars(root, &GLOBTAB));
    return EXIT_GOOD;

}

static int countParam(Node* nodeParam){
    assert(nodeParam->label == ListTypVar);
    Node* nodeByType_t = nodeParam->firstChild;
    int i = 0;
    for (; nodeByType_t ; nodeByType_t = nodeByType_t->nextSibling, i++){}
    return i;
}

/**
 * @brief renvoie une liste chainée des paraùetre dans leur ordre  
 * @retval 1 aucun pb
 * @retval 0 erreur d'alloc
 */
static Exit_status addParametre(Node* root, TableSymbols *localTable, Symbol* param[128]){
    assert(root);    
    assert(root->label == ListTypVar || root->label == Void);

    if (root->label == Void) return EXIT_GOOD;

    Node* nodeByType_t = root->firstChild;
    int i = 0;
    int nbParam = countParam(root);
    if (nbParam > 127) return EXIT_NO_MEM;
    // l'adresse du 7eme paramètre qu'on dec de 8 (octets) à chaque itération
    // * + taille(adr ret) + taille(adr ancien rbp) = 8 + 8 = 16
    // * + 8                                        = la taille demandée pour stocker un param
    // * + nbParam - 6                              = le nombre de paramètre qui ne tiennent pas sur des registres  
    // * - 8                                        = on commence à l'addresse 0 et pas 1 (nbParam est la taille donc 1 indice de décalage )
    // = offset + taille_case * nb_param_sur_la_pile - décalage_pour_avoir_une_vraie_adresse
    int adresse_max =  16 + 8 * (nbParam - 6 - 1);

    for (; nodeByType_t ; nodeByType_t = nodeByType_t->nextSibling, i++){ 
        Type_t type =  strToType(nodeByType_t->string);
        char *id = nodeByType_t->firstChild->string; 
        Symbol *s = getNewSymbol();
        VERIFIE_ALLOC_GOOD(s)
        if (i < 6)
            set_symbol_withAdresse(s, id, type, &localTable->last_adresse_dispo, AUTOMATIQUE);
        else{
            set_symbol(s, id, type);
            setRelativeAdresse(s, adresse_max);
            adresse_max -= 8;
        }
        Seau nouveauSeau;
        VERIFIE_GOOD_STATUS(addSymbolIfAbs(&nouveauSeau, localTable, s, nodeByType_t))
        param[i] = nouveauSeau->symbol;
    }
    param[i] = NULL;
    
    return EXIT_GOOD;
}


static Exit_status addPrototype(Node* root, TableSymbols *loctab){
    assert(root);
    assert(root->label == EnTeteFonct);

    char *id = SECONDCHILD(root)->string;
    
    Type_t type = strToType(FIRSTCHILD(root)->string);

    if (type == TYPE_INT && !strcmp(id, "main")) {
        set_main_flag();
    }
    Symbol *s = getNewSymbol();
    VERIFIE_ALLOC_GOOD(s)
    set_symbol(s, id, type);
    setSymIFunction(s, MAXLOCTAB);
    VERIFIE_GOOD_STATUS(addParametre(THIRDCHILD(root), loctab, getParam(s)))
    
    VERIFIE_GOOD_STATUS(addSymbolIfAbs(NULL, &GLOBTAB, s, SECONDCHILD(root)))

    return EXIT_GOOD;
}

static Exit_status addLocalVars(Node* root, TableSymbols *loctab){
    assert(root);
    assert(root->label == DeclVarsLocal);


    VERIFIE_GOOD_STATUS(addListVars(FIRSTCHILD(root), loctab));
    VERIFIE_GOOD_STATUS(addListVars(SECONDCHILD(root), loctab));
    return EXIT_GOOD;
}



static Exit_status creatFunctionSymbolTable(Node* root, TableSymbols *loctab){
    assert(root);
    assert(root->label == DeclFonct);

    loctab->scope = LOCAL;
    loctab->last_adresse_dispo = 0;

    VERIFIE_GOOD_STATUS(addPrototype(FIRSTCHILD(root), loctab))
    VERIFIE_GOOD_STATUS(addLocalVars(FIRSTCHILD(SECONDCHILD(root)), loctab))

    return EXIT_GOOD;
}

// l'ajout des param est très semblables à celui des autres fonction, mais comme ce ne sont pas des noeuds, c'est un peu lourd de changer les autres fonctions juste pour adapter à un ajout de paramètre qui n'est pas contenu dans un noeud 
static Exit_status addBuiltin(char *id, Type_t returnVal, Type_t param[MAX_PARAM]){

    Symbol *sym = getNewSymbol();
    VERIFIE_ALLOC_GOOD(sym)
    set_symbol(sym, id, returnVal);
    setSymIFunction(sym, MAXLOCTAB);
    
    int i = 0;
    for (; param[i] != TYPE_VOID ; i++){ 
        if (i > 127) exit(0);
        Type_t type =  param[i];
        char *name_param = NULL; 
        // create_name_param(name_param, i);

        Symbol *s = getNewSymbol();
        VERIFIE_ALLOC_GOOD(s)
        set_symbol(s, name_param, type);

        Seau nouveauSeau;

        VERIFIE_GOOD_STATUS(initSeau(&nouveauSeau, s, name_param));
        nouveauSeau->nextSeau = LOCTAB(MAXLOCTAB).tab[i];
        LOCTAB(MAXLOCTAB).tab[i] = nouveauSeau;

        setSymParamI(sym, i, nouveauSeau->symbol);
    }
    setSymParamI(sym, i, NULL);

    MAXLOCTAB++;
    VERIFIE_GOOD_STATUS(addSymbolIfAbs(NULL, &GLOBTAB, sym, NULL))
    return EXIT_GOOD;
}

static Exit_status addBuiltins(){
    struct  {
        char* id;
        Type_t returnVal;
        Type_t param[MAX_PARAM];
    } builtin_prototype[] = {
        {.id = "getchar", .returnVal = TYPE_CHAR, .param = {TYPE_VOID}},
        {.id = "getint" , .returnVal = TYPE_INT , .param = {TYPE_VOID}},
        {.id = "putchar", .returnVal = TYPE_VOID, .param = {TYPE_CHAR, TYPE_VOID}},
        {.id = "putint" , .returnVal = TYPE_VOID, .param = {TYPE_INT , TYPE_VOID}},
        {.id = NULL}
    };

    for (int i = 0; builtin_prototype[i].id; i++){
        VERIFIE_GOOD_STATUS(addBuiltin(builtin_prototype[i].id, builtin_prototype[i].returnVal, builtin_prototype[i].param))
        LOCTAB(i).scope = LOCAL;
    }
    return EXIT_GOOD;
}


static void affiche_tab(TableSymbols *tab){
    // printf("------------------------------------------------------------");
    printf("scope = %s\n", (tab->scope == GLOBAL) ? "GLOBAL":"LOCAL");
    for (int i = 0; i < MAX_SEAUX ; i++){
        Seau tmp = tab->tab[i];
        while (tmp){
            printf("----------------------------------------------------------------------------------------\n");
            affiche_symbol(tmp->symbol, tab->scope);
            int itab;
            itab = getFunIdTable(tmp->symbol);
            if (itab > 3){
                printf("++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++\n");
                printf("Tables des symboles : \n");
                affiche_tab(&LOCTAB(itab));
                printf("++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++\n");
            }
            tmp = tmp->nextSeau;
        }
    }
}

void affiche_tabs(void){
    affiche_tab(&GLOBTAB);

}

Exit_status construitTables(Node* root){
    assert(root);
    assert(root->label == Prog);

    VERIFIE_GOOD_STATUS(addBuiltins())

    VERIFIE_GOOD_STATUS(creatGlobalSymbolTable(FIRSTCHILD(root)));

    Node* fonction = FIRSTCHILD(SECONDCHILD(root));

    for (; fonction ; fonction = fonction->nextSibling, MAXLOCTAB++){
        if (MAXLOCTAB > MAX_FUN){
            printf("trop de fonction\n");
            return EXIT_NO_MEM;
        }
        VERIFIE_GOOD_STATUS(creatFunctionSymbolTable(fonction, &LOCTAB(MAXLOCTAB)))
    }
    if (!have_main()){
        printErr(NoMain, NULL);
        return EXIT_SEM_ERR;
    }
    return EXIT_GOOD;
}


static void freeTable(TableSymbols ts){
    for (int i = 0; i < MAX_SEAUX; i++){
        if (ts.tab[i]){
            freeSeaux(&ts.tab[i]);
        }
    }
}

void freeTables(){
    freeTable(GLOBTAB);
    for (int i = 0; i < MAXLOCTAB; i++)
        freeTable(LOCTAB(i));
}