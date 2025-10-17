#include <stdlib.h>
#include <assert.h>

#include "semantique.h"
#include "tree.h"
#include "table_symbole.h"
#include "table_sym_utils.h"
#include "symbole.h"
#include "erreur.h"
#include <stdbool.h>

#define AFFECTE_ET_VERIFIE_STATUS(lval, rval) \
                {                             \
                    lval = rval;              \
                    if (STATUS_ERR == lval){  \
                        return STATUS_ERR ;   \
                    }                         \
                }                             
                

/*
on va ajouter :
    * peut-être mêtre à jour l'arbre pour indiquer les instructions qui ne seront jamais executer et donc qu'on a pas besoin de les ecrire 
*/


typedef enum {
    NO_RETURN,
    RETURN_INCOMPLET,
    RETURN_COMPLET
} Status_return;

static int is_expression(label_t label){
    switch (label){
        case (Num):  
        case (Character):  
        case (Ident):  
        case (Order):  
        case (Eq):  
        case (And):  
        case (Or):  
        case (Unary):  
        case (Binary):  
        case (AppelFonction):  
            return 1;
        default:
            print_label(label);
            return 0;
    }
}

static Status_sem verifie_type_exp(Node* exp, itab_t itab, Type_t*);
static Status_sem verifie_affectation(Node* instr, itab_t itab);
static Status_sem verifie_if(Node* instr, itab_t itab, Type_t returnWanted, Status_return*);
static Status_sem verifie_while(Node* instr, itab_t itab, Type_t returnWanted, Status_return*);
static Status_sem verifie_ifElse(Node* instr, itab_t itab, Type_t returnWanted, Status_return*);
static Status_sem verifie_appel(Node* instr, itab_t itab, Type_t*);
static Status_sem verifie_return(Node* instr, itab_t itab, Type_t returnWanted);
static Status_sem verifie_instr(Node* instr, itab_t itab, Type_t returnWanted, Status_return*);
static Status_sem verifie_suiteInstr(Node* suiteInstr, itab_t itab, Type_t returnWanted, Status_return*);
static Status_sem verifie_condition(Node* cond, itab_t itab);



static Status_sem verifie_condition(Node* cond, itab_t itab){
    Type_t type_expr;
    Status_sem status;
    AFFECTE_ET_VERIFIE_STATUS(status, verifie_type_exp(cond, itab, &type_expr));
    if (type_expr != TYPE_VOID){
        return status;
    }
    // on utilise une fonction de type void, d'ou le second child, car l'id de la fonction est contenu dans le seconchild de AppelFonct
    printErr(VoidNotIgnored, FIRSTCHILD(cond));
    return STATUS_ERR;
}

static Status_sem verifie_affectation(Node* affInstr, itab_t itab){
    assert(affInstr->label == Affectation);
    assert(itab != -1);

    Type_t type_lval;
    Type_t type_rval;
    type_lval = lookupVariable(itab, FIRSTCHILD(affInstr)->string);
    // on essaye de faire une affectation sur une var inexistante
    if (type_lval == NONE){
        printErr(Undeclared, FIRSTCHILD(affInstr));
        return STATUS_ERR;
    }

    Status_sem status;
    AFFECTE_ET_VERIFIE_STATUS(status, verifie_type_exp(SECONDCHILD(affInstr), itab, &type_rval));
    
    if (type_rval == TYPE_VOID){ 
        /*
        void f(void){}
        int main(void){
            int a; 
            a=f();
        }
        */
        printErr(VoidNotIgnored, SECONDCHILD(affInstr));
        return STATUS_ERR;
    }
    if (type_rval > type_lval) { // -> si on doit tronquer la valeur droite 
        printWarn(Troncature, affInstr);
        return STATUS_WARN; // POUR L'INSTANT ON S'EN FICHE, MAIS PEUT-ETRE PLUS TARD SERA UTILE
    }
    return STATUS_GOOD;
}



// est-ce qu'il peut y avoir un warning ici ? si oui, penser à le remonter (jsp si c'est utile..)
static Status_sem verifie_type_exp(Node* exp, itab_t itab, Type_t* type_expr){
    // on choisie de vérifier toute les existance de variable mm si on pourait dirrectement le faire facilement pdt la compil 
    assert(is_expression(exp->label));
    assert(itab != -1);

    Status_sem status = STATUS_GOOD;
    
    switch (exp->label){
        case (Num)      : 
            *type_expr = TYPE_INT;
            break; 
        case (Character): 
            *type_expr = TYPE_CHAR;  
            break;
        case (Ident):   
            *type_expr = lookupVariable(itab, exp->string);  
            // cette variable n'existe pas :(
            if (*type_expr == NONE){
                printErr(Undeclared, exp);
                return STATUS_ERR;
            }
            break;
        case (AppelFonction): 
            AFFECTE_ET_VERIFIE_STATUS(status, verifie_appel(exp, itab, type_expr));
            break;
        case (Order): 
        case (Eq):  
        case (And):  
        case (Or):  
        case (Binary):  
           
        // on boucle sur les enfants (1 si unary, 2 sinn) de l'expression, on regarde rec leur validité et leur type
        case (Unary):

            for (Node* node_expr = FIRSTCHILD(exp); node_expr ; node_expr = node_expr->nextSibling ){
                Status_sem status_sous_expr;
                AFFECTE_ET_VERIFIE_STATUS(status_sous_expr, verifie_type_exp(node_expr, itab, type_expr));
                if (*type_expr == TYPE_VOID){
                    printErr(VoidInvalidUse, FIRSTCHILD(node_expr));
                    return STATUS_ERR;    
                }
                // on ne change le status de l'expression que si un enfant est pire qu'elle
                if (status < status_sous_expr) {
                    status = status_sous_expr;
                }
            }
            // toutes ces expressions sont de type int
            *type_expr = TYPE_INT; 
            break;
        default:;
    }
    return status; // on arrive jamais ici normalement 
}


static Status_sem verifie_while(Node* whileInstr, itab_t itab, Type_t returnWanted, Status_return *status_return){
// duplication de code du if 
    assert(whileInstr->label == While);
    assert(itab != -1);

    Status_return status_return_instr = NO_RETURN;

    Status_sem status_cond;
    Status_sem status_instr;

    AFFECTE_ET_VERIFIE_STATUS(status_cond, verifie_condition(FIRSTCHILD(whileInstr), itab))
    
    AFFECTE_ET_VERIFIE_STATUS(status_instr, verifie_instr(SECONDCHILD(whileInstr), itab, returnWanted, &status_return_instr))
    
    if (NO_RETURN != status_return_instr){
        *status_return = RETURN_INCOMPLET;
    }
    // return warn si warn présent, potentiellement inutile (si on fait rien du warn plus tard)
    return (status_cond > status_instr) ? status_cond : status_instr;
}

/**
 * 
 * @retval TYPE_VOID si au moins un des returns (if ou else) n'est pas égal à returnWanted
 */
static Status_sem verifie_ifElse(Node* ifElseInstr, itab_t itab, Type_t returnWanted, Status_return *status_return){
    assert(ifElseInstr->label == IfElse);
    assert(itab != -1);
    
    Status_sem status;
    Status_sem status_instr;

    Node *instr;
    int nb_instr = 0;
    int nb_return = 0;
    AFFECTE_ET_VERIFIE_STATUS(status, verifie_condition(FIRSTCHILD(ifElseInstr), itab))
    
    for (instr = SECONDCHILD(ifElseInstr); instr; nb_instr++, instr = instr->nextSibling){
        Status_return status_return_instr = NO_RETURN;
        AFFECTE_ET_VERIFIE_STATUS(status_instr, verifie_instr(instr, itab, returnWanted, &status_return_instr))
        
        switch (status_instr){
            case STATUS_ERR :
                return STATUS_ERR;
            case STATUS_WARN:
                status = status_instr;
            default:;
        }
        switch (status_return_instr){
            case RETURN_COMPLET: 
                nb_return++;
                break;
            case RETURN_INCOMPLET:
                *status_return = RETURN_INCOMPLET;
            default:;
        }
    }
    // si chaque sous instructions est complète en return, alors le bloc appelant est complet 
    if  (nb_return == nb_instr){
        *status_return = RETURN_COMPLET;
    }
    // si 0 return dans les enfant et que le parent n'avait pas de return, alors il n'en a toujours pas
    // ne sert à rien xd
    else if (nb_return == 0 && *status_return == NO_RETURN){ 
        *status_return = NO_RETURN;    
    }
    // sinon s'il existe un unque enfant incomplet ou que le statut du parent a déja été set (uniquement possible dans la boucle du dessus)
    else{
        *status_return = RETURN_INCOMPLET;    
    }
    return status;
}

static Status_sem verifie_args(Node* argList, Symbol *funSymb, itab_t itab){
    assert(funSymb);
    assert(argList->label == Arguments);

    Node* argNode;
    int iParam = 0;
    Type_t typeArg, typeParam;
    Status_sem status = STATUS_GOOD;
    Status_sem status_arg_expr;

    // penser à mettre tout ca dans une fonction pcq c quoi cette fonction de 15 km
    for ( argNode = FIRSTCHILD(argList); argNode ; argNode = argNode->nextSibling, iParam++){
        // status_arg_expr   = verifie_type_exp(argNode, itab, &typeArg);
        AFFECTE_ET_VERIFIE_STATUS(status_arg_expr, verifie_type_exp(argNode, itab, &typeArg))
        // après le préporcesseur, on a bcp de lignes qui ne servet à rine mais pg pour l'instant
        switch (status_arg_expr){
            case STATUS_ERR :
                return STATUS_ERR;
            case STATUS_WARN: // NORMALEMENT CE CAS N'EXISTE PAS
                status = STATUS_WARN;
            case STATUS_GOOD:
                if (typeArg == TYPE_VOID){
                    printErr(VoidInvalidUse, FIRSTCHILD(argNode));
                    return STATUS_ERR;
                }
        }

        typeParam = lookupParamByIndex(funSymb, iParam);

        if (typeParam == TYPE_VOID){
            printErrWithStr(ToManyArgs, argNode, getNameSymbol(funSymb)); // trop d'arg
            return STATUS_ERR;
        } 
        if (typeArg > typeParam){
            printWarn(Troncature, argNode);
            status = STATUS_WARN;
        }
    }
    if (lookupParamByIndex(funSymb, iParam) != TYPE_VOID){
        // printErrWithStr(err, node, getNameSymbol(funSymb));
        printErrWithStr(ToFewArgs, argList, getNameSymbol(funSymb)); // pas assez d'arg
        return STATUS_ERR;   
    }
    return status;
}



static Status_sem verifie_appel(Node* appelInstr, itab_t itab, Type_t *typeAppel){
    assert(appelInstr->label == AppelFonction);
    assert(itab != -1);

    Symbol *funSymb; 
    Status_sem status;
    // pas opti d'appeler lookupVariable et getFunSymbol mais osef pour l'instant
    if (NONE != lookupVariable(itab, FIRSTCHILD(appelInstr)->string)){
        printErr(NotAfunction, FIRSTCHILD(appelInstr)); 
        *typeAppel = NONE;
        return STATUS_ERR;
    }
    funSymb = getFunSymbol(FIRSTCHILD(appelInstr)->string);
    if (!funSymb){
        printErr(DeclarationImplicite, FIRSTCHILD(appelInstr)); 
        *typeAppel = NONE;
        return STATUS_ERR;
    }  
    AFFECTE_ET_VERIFIE_STATUS(status, verifie_args(SECONDCHILD(appelInstr), funSymb, itab)) 
    
    // après avoir vérif la sémantique, on récup le type de la function
    *typeAppel = getSymbolType(funSymb);
    
    return status;
}

static Status_sem verifie_if(Node* ifInstr, itab_t itab, Type_t returnWanted, Status_return* status_return){
// duplication de code du while 
    assert(ifInstr->label == If);
    assert(itab != -1);

    Status_return status_return_instr = NO_RETURN;

    Status_sem status_cond;
    Status_sem status_instr;

    // pour arreter l'analyse de l'instr dès une erre trouvée dans CONDITION
    AFFECTE_ET_VERIFIE_STATUS(status_cond, verifie_condition(FIRSTCHILD(ifInstr), itab))

    // pour arreter l'analyse de l'instr dès une erre trouvée dans INSTRUCTION
    AFFECTE_ET_VERIFIE_STATUS(status_instr, verifie_instr(SECONDCHILD(ifInstr), itab, returnWanted, &status_return_instr))
    
    // si on est dans un if/while et qu'on a eu des return, le status_return du bloc appelant N'EST PAS COMPLET
    // il peut être COMPLET en théorie ex : "if (1) return 1;" -> on return forcément dans le bloc appelant car tautologie. mais faudrait simuler une traduction -> très RELOU voir infaisable complètement ?
    // voir plus tard pour l'ajt sur les cas simples ex: (entier\{0}); (entier\{0} && entier\{0}); (entier\{0} || truc);(entier\{0} || truc); 
    if (NO_RETURN != status_return_instr){
        *status_return = RETURN_INCOMPLET;
    }
    // return warn si warn présent, potentiellement inutile (si on fait rien du warn plus tard)
    return (status_cond > status_instr) ? status_cond : status_instr;
}


static Status_sem verifie_return(Node* returnNode, itab_t itab, Type_t returnWanted){
    assert(returnNode->label == Return);
    assert(itab != -1);

    Type_t returnGot = TYPE_VOID;

    if (FIRSTCHILD(returnNode) != NULL) {
        Status_sem status;
        AFFECTE_ET_VERIFIE_STATUS(status, verifie_type_exp(FIRSTCHILD(returnNode), itab, &returnGot))
    }
    
    if (returnWanted != returnGot){
        Node* node_err = (FIRSTCHILD(returnNode)) ? FIRSTCHILD(returnNode):returnNode;
        if  (returnWanted == TYPE_VOID || returnGot == TYPE_VOID){
            // pas bon sur le message d'err mais pg on changera plus tard
            printErrWithStr(WrongReturn, node_err, TYPETOSTRING(returnWanted));
            return STATUS_ERR;
        }
        if (returnGot == TYPE_INT) { 
            // et returnWanted == TYPE_CHAR, mais c'est sûr vu que returnwanted !=returngot et qu'on a que 2 types
            printWarn(Troncature, node_err);
            return STATUS_WARN;
        }       
    }
    return STATUS_GOOD;
}

/*
@retval 1 il ya eu des return 
@retval 0 pas de return 
*/
static Status_sem verifie_instr(Node* instr, itab_t itab, Type_t returnWanted, Status_return *status_return){
    assert(itab != -1);
    assert(1);

    Status_return   status_return_instr = NO_RETURN;
    Status_sem      status_sem          = STATUS_GOOD;

    switch (instr->label){
        case (Affectation):
            status_sem = verifie_affectation(instr, itab);
            break;
        case (If):
            status_sem = verifie_if(instr, itab, returnWanted, &status_return_instr); // distingué du while même s'ils font la même chose, pour diminuer la difficulter si sémantique x compilation tarplu
            break;
        case (While):
            status_sem = verifie_while(instr, itab, returnWanted, &status_return_instr); // distingué du while même s'ils font la même chose, pour diminuer la difficulter si sémantique x compilation tarplu
            break;
        case (IfElse):;
            status_sem = verifie_ifElse(instr, itab, returnWanted, &status_return_instr);
            break;
        case (AppelFonction):;
            Type_t _;
            status_sem = verifie_appel(instr, itab, &_);
            break;
        case (Return):
            *status_return = RETURN_COMPLET;
            status_sem = verifie_return(instr, itab, returnWanted);
            break;
        case (SuiteInstr):
            status_sem = verifie_suiteInstr(instr, itab, returnWanted, &status_return_instr);
            break;
        case (InstrVide): // on a mis ca pour être exaustif dans les instr, mais ne fait rien 
            break;
        default:;
    }
    // on ne change le status_return du bloc appelant que si status_return_instr apporte des return 
    /*
    **exemple1** :
    int main(void){      <- status_return[du bloc appelant] (avant d'entrer dans le bloc suivant) = NO_RETURN
        if (1) {         <- status_return_instr (suite à l'apppel de vérif_if)                    = RETURN_INCOMPLET  (set à incomplet même si son enfant est complet car if simple ne peut pas être complet)
            return 1;    <- status_return_instr (recursif)                                        = RETURN_COMPLET
        }
    }          
    -> le main n'avait aucun return, maintenant il en a, celui de ses instructions enfants donc du "if" (RETURN_INCOMPLET)
    */
    /*
    **exemple2** :
    int main(void){      <- status_return[du bloc appelant] (avant d'entrer dans le bloc suivant) = NO_RETURN
        if (cond)        <- status_return_instr  (suite à l'apppel de vérif_ifElse)               = RETURN_INCOMPLET     (set à complet car ses 2 enfants sont complets) 
            return 1;    <- status_return_enfantIfElse1 (rec)                                     = RETURN_COMPLET  
        else                                                                  
            return 1;    <- status_return_enfantIfElse2 (rec)                                     = RETURN_COMPLET  
    }          
    -> le main n'avait aucun return, maintenant il en a, celui de ses instructions enfants donc du "ifElse" (RETURN_COMPLET)
    */
    if (*status_return < status_return_instr){
        *status_return = status_return_instr;
    }
    
    return status_sem;
}

/*
@retval 1 s'il ya eu un return dans la suite d'instr
@retval 0 si pas de return dans la suite d'instr
*/
static Status_sem verifie_suiteInstr(Node* suiteInstr, itab_t itab, Type_t returnWanted, Status_return* status_return){
    assert(suiteInstr->label == SuiteInstr);
    assert(itab != -1);

    int warning_printed = 0;

    Status_sem status_sem = STATUS_GOOD;
    Status_sem status_sem_instr;
    *status_return = NO_RETURN;
    Status_return status_return_instr = NO_RETURN;

    for (Node *instr = FIRSTCHILD(suiteInstr); instr; instr=instr->nextSibling){

        if (*status_return == RETURN_COMPLET && !warning_printed){
            warning_printed = 1;
            status_sem = STATUS_WARN;
            printWarn(Unreachable, instr);
        }
        status_sem_instr = verifie_instr(instr, itab, returnWanted, &status_return_instr);
        if (STATUS_ERR != status_sem){
            switch (status_sem_instr){
                case STATUS_WARN:
                    status_sem = STATUS_WARN;
                    break;
                case STATUS_ERR:
                    status_sem = STATUS_ERR;
                    break;
                default:;
            }
        }   
        // on ne met à jour le status return de la fonction que l'instruction apporte des return -> le status return de la fonction ne peut pas diminuer au fil des appels
        /*
        exemple1 :
        int main(void) {
            getint();           // ne change pas la veleur de status_return
            return 1;           // set status_return à RETURN_COMPLET
        }
        */
        /*
        exemple1 :
        int main(void) {
            return 1;           // set status_return à RETURN_COMPLET
            getint();           // ne diminuera pas la veleur de status_return
        }
        */ 
        // JE CROIS QUE CA SERT ABSOLUMENT À RIEN, MAIS JE VEUX PS L'ENLEVER 
        // CA SERT POTENTIELLEMENT À RIEN CAR status_return_instr est mis à no return qu'une seule fois hors de la boucle, puis ensuite il augmente ou reste le même car on fait la même vérification dans vérif_instr
        // ya vraiment moyen qu'on n'ait pas besoin de 2 vars status_return et status_return_instr et qu'on peut directement passer status_return à vérif_instr
        // on tente pas de l'enlever pcq on l'a mise après avoir un peu réflechit, donc elles ont peut-etre une utilité qu'on a oublié
        // VOIR PLUS TARD
        if (*status_return < status_return_instr){
            *status_return = status_return_instr;
        }
    }
    return status_sem;
}


Status_sem verifie_semantique(Node* root){
    assert(root);
    assert(root->label == Prog);

    // status sémantque du code entier
    Status_sem status_sem = STATUS_GOOD;
    
    for(Node *declFonct = FIRSTCHILD(SECONDCHILD(root)); declFonct; declFonct = declFonct->nextSibling){
        
        Node *suiteInstr = SECONDCHILD(SECONDCHILD(declFonct));
        Node* enTeteFonct = declFonct->firstChild;
        // index de la table des symbole de la fonction analysée
        itab_t itab = getIndexFuctionById(SECONDCHILD(enTeteFonct)->string);
        // type de retour de la fonction analyséee
        Type_t returnWanted = strToType(FIRSTCHILD(enTeteFonct)->string);
        // status de retour de la fonction analysée
        Status_return status_return = NO_RETURN;

        // status sémantique de la fonction analysée
        Status_sem status_sem_fonction;
        status_sem_fonction = verifie_suiteInstr(suiteInstr, itab, returnWanted, &status_return);
        if (STATUS_ERR != status_sem){
            switch (status_sem_fonction){
                case STATUS_WARN:
                    status_sem = STATUS_WARN;
                    break;
                case STATUS_ERR:
                    status_sem = STATUS_ERR;
                    break;
                default:;
            }
        } 
        if (returnWanted == TYPE_VOID){
            continue;
        }
        switch (status_return){
            case NO_RETURN:
                status_sem = STATUS_ERR;
                printErr(NoReturn, SECONDCHILD(enTeteFonct)); 
                break;    
            case RETURN_INCOMPLET:
                // on ne met à jour le status de retour que si le prog ne contient pas d'erreur
                if (STATUS_ERR != status_sem){
                    status_sem = STATUS_WARN;
                }
                printWarn(NonVoidFun, SECONDCHILD(enTeteFonct));
            default:;
        }
    }
    return status_sem;
}


