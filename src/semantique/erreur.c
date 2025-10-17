#include <stdio.h>
#include <assert.h>
#include <stdlib.h>

#include "erreur.h"
#include "tree.h"

#define ROUGE "\x1b[31m"
#define RESET "\x1b[0m"
#define BLUE  "\x1b[34m"

static const char *StringFromErreur[] = {
    FOREACH_ERREUR(GENERATE_STRING)
  /* list all other node labels, if any */
  /* The list must coincide with the label_t enum in tree.h */
  /* To avoid listing them twice, see https://stackoverflow.com/a/10966395 */
};

static const char *StringFromWarning[] = {
    FOREACH_WARNING(GENERATE_STRING)
  /* list all other node labels, if any */
  /* The list must coincide with the label_t enum in tree.h */
  /* To avoid listing them twice, see https://stackoverflow.com/a/10966395 */
};


void printErr(Erreur err, Node* node){
    
    printErrWithStr(err, node, NULL);
}

void printErrWithStr(Erreur err, Node* node, const char *chaine){
    
    fprintf(stderr, ROUGE"ERREUR: "RESET);
    if (node)
        fprintf(stderr, "%s|%d:%ld: \n", StringFromErreur[err], node->lineno, node->charno);
    if (!chaine)
        chaine = (node && node->string)? node->string : "";
    switch (err){
        case Redeclaration:
            fprintf(stderr, "Redeclaration de %s \n", chaine);
            break;
        case Undeclared:
            fprintf(stderr, "'%s' undeclared (first use in this function)\n", chaine);
            break;
        case VoidNotIgnored:
            fprintf(stderr, "'%s' void value not ignored as it ought to be\n", chaine);
            break;
        case VoidInvalidUse:
            fprintf (stderr, "'%s' invalid use of void expression\n", chaine);
            break;
        case ToFewArgs:
            fprintf(stderr, "too few arguments to function '%s'\n", chaine);
            break;
        case ToManyArgs:
            fprintf(stderr, "too many arguments to function '%s'\n", chaine);
            break;
        case DeclarationImplicite:
            fprintf(stderr, "implicit declaration of function '%s'\n", chaine);
            break;
        case WrongReturn:
            fprintf(stderr, "Return wanted : %s\n", chaine);
            break;
        case RedefinitionBuilint:
            fprintf(stderr, "Redefinition de %s\n", chaine);
            break;
        case NotAfunction:
            fprintf(stderr, "called object '%s' is not a function\n", chaine);
            break;
        case NoMain:
            fprintf(stderr, "Absence de main\n");
            break;
        case NoReturn:
            fprintf(stderr, "No return in function '%s' \n", chaine);
            break;
    }  
}

void printWarn(Warning warn, Node* node){
    printf(BLUE"warning: "RESET"%s|%d:%ld: \n", StringFromWarning[warn], node->lineno, node->charno);
    char *chaine = (node->string)? node->string : "";
    switch (warn){
        case Troncature:
            printf("Espace insuffisent pour stocker %s \n", chaine);
            break;
            
        case NonVoidFun:
            printf("'%s' control reaches end of non-void function \n", chaine);
            break;
        
        case Unreachable:
            printf("'%s' Unreachable code\n", chaine);
    }
    
}

