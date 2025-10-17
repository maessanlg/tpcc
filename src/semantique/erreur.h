#ifndef ERREUR_H
#define ERREUR_H

#include "tree.h"

/*
À CORRIGER
Le programmme cidessous est correct sémantiquemtnavec tpcc, mais pas en C : 
int a(void){
    return 0;
}
int main(void){
    int a; 
    a = a();
    return 0;
}

typedef enum * Erreur; 


*/
typedef enum {
    STATUS_GOOD,
    STATUS_WARN,
    STATUS_ERR
} Status_sem;


#define GENERATE_ENUM(ENUM) ENUM,
#define GENERATE_STRING(STRING) #STRING,


#define FOREACH_ERREUR(LABEL_ERREUR) \
        LABEL_ERREUR(Redeclaration) \
        LABEL_ERREUR(Undeclared) \
        LABEL_ERREUR(VoidNotIgnored) \
        LABEL_ERREUR(VoidInvalidUse) \
        LABEL_ERREUR(ToFewArgs) \
        LABEL_ERREUR(ToManyArgs) \
        LABEL_ERREUR(DeclarationImplicite) \
        LABEL_ERREUR(WrongReturn) \
        LABEL_ERREUR(RedefinitionBuilint) \
        LABEL_ERREUR(NotAfunction) \
        LABEL_ERREUR(NoMain) \
        LABEL_ERREUR(NoReturn) \


typedef enum  {
    FOREACH_ERREUR(GENERATE_ENUM)
} Erreur;


#define FOREACH_WARNING(LABEL_WARNING) \
LABEL_WARNING(Troncature) \
LABEL_WARNING(NonVoidFun) \
LABEL_WARNING(Unreachable) 
        

typedef enum  {
    FOREACH_WARNING(GENERATE_ENUM)
} Warning;

void printErrWithStr(Erreur err, Node* node, const char *chaine);
void printErr(Erreur err, Node* Node);
void printWarn(Warning, Node*);

#endif