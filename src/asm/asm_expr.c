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
#include "asm_appelFun.h"


extern FILE* out_asm;

/*
todo :
    - opérateur logique booleen
    - appel de fonction
    - variable
    - étendre le signe du char s'il est utilisé dans une expression
*/



// ira potentiellement dans utils 
// static void mov_if_dest(const char* const dest, const char* const src);//, Type_t);  
    // static void mov_if_dest(const char* const dest, const char* const src, Type_t typeDest, Type_t typeSrc);                                                  

/*
si JumpBool != NULL 
  on est dans une évaluation de condition -> il faudra executer une suite d'instr particuliere ou push bool
sinn 
  on est dans une évaluation normale


*/


// expression
static void traduit_opArithmetique(JumpBool*, char tpcOperator, Operande_et_Type);
static void traduit_unarySub(JumpBool*, char tpcOperator, Operande_et_Type);
static void traduit_opComp(JumpBool*, const char* const compTPC, Operande_et_Type);
static void traduit_opLogiqueBool(JumpBool*, itab_t itab, Node* , Operande_et_Type);
static void traduit_nombre(JumpBool*, int n, Operande_et_Type);
static void traduit_indent(JumpBool*, itab_t itab, const char* const truc, Operande_et_Type);
static void traduit_caractere(JumpBool*, const char* const caractereStr, Operande_et_Type);
// static void traduit_appelFun(itab_t itab, char*);

                                                  




// cette fonction touche à RAX, RCX, et si division à RDX
static void traduit_opArithmetique(JumpBool* jumpBool, char tpcOperator, Operande_et_Type o_t){
    assert (tpcOperator == '/' || tpcOperator == '+' || tpcOperator == '-' || tpcOperator == '*' || tpcOperator == '%');

    fprintf(out_asm, NT"; traduit opération arithmétque");
    char *asmOperator;
    switch (tpcOperator) {
        // on traite à par la divison

        case '%' : 
        case '/' : 
            fprintf(out_asm, NT"cdq"); // utile ?
            // fprintf(out_asm, NT"xor   rdx, rdx"); // utile ?
            asmOperator = "idiv"; 
            break; 
/*
cdq
rdx:rax [/] rcx 
xor rdx, rdx ; est plus rapide que mov rdx, 0
pop rcx
pop rax
idiv rcx
push rax
*/ 
        case '+' : asmOperator = "add" ; break;
        case '*' : asmOperator = "imul"; break;
        case '-' : asmOperator = "sub" ; break;
    }
    fprintf(out_asm, NT"pop   rcx"
           NT"pop   rax");
    fprintf(out_asm, NT"%5s %secx", asmOperator, (tpcOperator == '/' || tpcOperator == '%') ? "":"eax, ");
    
    Registres_t srcR = (tpcOperator == '%') ? RDX:RAX;
    // if (!is4Branchement(jumpBool)) 
    store_or_jump(jumpBool, o_t, creatOperandeRegistreInt(srcR));
    // mov_if_dest_else_push(o_t, creatOperandeRegistreInt(srcR));
/*   
rax [operateur] rcx
pop rcx   
pop rax     
[OPERATEUR] rax, rcx
push rax
*/
}

// cette fonction touche à RAX
// faire directement le neg 
static void traduit_unarySub(JumpBool* jumpBool, char tpcOperator, Operande_et_Type r_t){
    assert (tpcOperator == '-' || tpcOperator == '+');

    fprintf(out_asm, NT"; unary addsub");
    fprintf(out_asm, NT"pop   rax");
    if (tpcOperator == '-')
        fprintf(out_asm, NT"not   rax"
           NT"inc   rax");

    store_or_jump(jumpBool, r_t, creatOperandeRegistreInt(RAX));
    // mov_if_dest_else_push(r_t, creatOperandeRegistreInt(RAX));
        //    NT"push  rax");
    // mov_if_dest(r_t, registrePour);
}
// touche RAX et RCX
static void traduit_opComp(JumpBool* jumpBool, const char* const compTPC, Operande_et_Type o_t){
    char *jumpIf;
    // __uint64_t nbTrue = get_etiquette_number();
    // __uint64_t nbEnd  = get_etiquette_number();

    if (!strcmp(compTPC, ">")){
        jumpIf = "jg";
    }
    else if (!strcmp(compTPC, "<")){
        jumpIf = "jl";
    }
    else if (!strcmp(compTPC, "<=")){
        jumpIf = "jle";
    } 
    else if (!strcmp(compTPC, ">=")){
        jumpIf = "jge";
    } 
    else if (!strcmp(compTPC, "==")){
        jumpIf = "je";
    } 
    else if (!strcmp(compTPC, "!=")){
        jumpIf = "jne";
    } 
    else assert(0);

    fprintf(out_asm, NT"pop   rcx");
    fprintf(out_asm, NT"pop   rax"
           NT"cmp   rax, rcx"
           NT"%s et%ld", jumpIf, jumpBool->jmpTrue
        );
    fprintf(out_asm, NT"jmp et%ld", jumpBool->jmpFalse);

    
}

// cette fonction est de toute facon vouée à changer
// METTRE À JOUR POUR OPTI MOVREGISTER MAIS FLM POUR L'INSTANT
// voir pus tard pour le recyclage des adresses
static void traduit_opLogiqueBool(JumpBool* jumpBool, itab_t itab, Node* nodeOp, Operande_et_Type o_t
                                    // , void (*fonction_si_vrai)(void)
                                    // , void (*fonction_si_faux)(void)
                                    ){
    assert(nodeOp->label == And || nodeOp->label == Or || nodeOp->label == Unary);
/*
    a && b       |       a || b      |
--------------------------------------
    cmp a, 0     |    cmp a, 0       |                     
    je faux_sur  |    jne vrai_sur   |  x                    
    cmp b, 0     |    cmp b, 0       |          
    je faux_sur  |    jne vrai_sur   |  x                     
    push 1       |    push 0         |  x                 
    jmp end      |    jmp end        |                   
    faux_sur:    |    vrai_sur:      |                   
    push 0       |    push 1         |  x                 
    end:         |    end:           |                   

on ne push que si on est pas dans une condition   
*/
    Type_expr_bool typeExpr;
    JumpBool jumpBoolChild;
    
    setTypeExpr(&typeExpr, nodeOp);

    setJumpBool(jumpBool, &jumpBoolChild, typeExpr, 0);

    write_expr(&jumpBoolChild, itab, FIRSTCHILD(nodeOp), operande_none());

    __uint64_t etiquette_tmp;
    switch (typeExpr){
        case BOOL_OR  : etiquette_tmp =  jumpBoolChild.jmpFalse ; break;
        case BOOL_AND : etiquette_tmp =  jumpBoolChild.jmpTrue; break;
        default : return;
    }
    setJumpBool(jumpBool, &jumpBoolChild, typeExpr, 1);

    fprintf(out_asm, N"et%ld:", etiquette_tmp);
    write_expr(&jumpBoolChild, itab, SECONDCHILD(nodeOp), operande_none());
    
}

// SUPPRIMER CE PARAMETRE DE NULOS PCQ FLM DE FAIRE DES TRUC BIZARRE JUSTE POUR TUILISER UNE MACRO
static void traduit_nombre(JumpBool* jumpBool, int n, Operande_et_Type o_t){

    // fprintf(out_asm, NT"push %d", n);
    // if (registre_et_type_r_none(r_t)){                                
    //     fprintf(out_asm, NT"mov %s, %d", movRegister, n);        
    // }                                               
    // else                                                      
    //     fprintf(out_asm, NT"push  %d", n); 

    char constante_str[20];
    sprintf(constante_str, "%d", n);
    store_or_jump(jumpBool, o_t, creat_operande_constante_t(constante_str, TYPE_INT));
    // mov_if_dest_else_push(o_t, creat_operande_constante_t(constante_str, TYPE_INT));
    
}

// CONTINUER LES MIS À JOUR

// A FAIRE 
static void traduit_indent(JumpBool* jumpBool, itab_t itab, const char* const ident, Operande_et_Type o_t){
    Symbol *symbole = getSymbolInScope(itab, ident);
    Type_t type = getSymbolType(symbole);

    int adresse = getAdresseRelative(symbole);
    char mem[50];

    const char *base = getBaseAlloc(symbole);

    sprintf(mem, "[%s + %d]", base, adresse);
    // vider rax ???
    // fprintf(out_asm, "xor   rax, rax");
    // movsx eax, [rbp + adresse - type]
    // fprintf(out_asm, NT"movsx eax, [rbp + %d - %d]", adresse, type);
    // fprintf(out_asm, NT"push  rax");
    if (operande_is_none(o_t)){
        Operande_et_Type dest = creat_operande_registre_t(RAX, type);
        mov_if_dest_else_push(dest, creat_operande_memory_t(mem, type));
        // fprintf(out_asm, NT"push  rax");
        if (jumpBool){
            // duplication de ligne
            fprintf(out_asm, NT"cmp %s %s, 0", getSpeTaille(type), getOperandeStr(dest));
            fprintf(out_asm, NT"jne et%ld", jumpBool->jmpTrue);
            fprintf(out_asm, NT"jmp et%ld", jumpBool->jmpFalse);
        }
        else {
            fprintf(out_asm, NT"push  rax");     
        }
    }
    else {
        store_or_jump(jumpBool, o_t, creat_operande_memory_t(mem, type));
        // mov_if_dest_else_push(o_t, creat_operande_memory_t(mem, type));
    }
    // if (operande_is_none(o_t)){
    //     fprintf(out_asm, NT"push  rax");
    // }
}

// corriger ca 
static void traduit_caractere(JumpBool* jumpBool, const char* const caractereStr, Operande_et_Type o_t){
    const char *ascii;
    char str[10];
    char caractere = caractereStr[2];

    if (caractereStr[1] == '\\')
        switch (caractere){
            case '0' :
                ascii = "0"; break;
            case 'a' :
                ascii = "7"; break;
            case 'b' :
                ascii = "8"; break;
            case 't' :
                ascii = "9"; break;
            case 'n' :
                ascii = "10"; break;
            case 'v' :
                ascii = "11"; break;
            case 'f' :
                ascii = "12"; break;
            case 'r' :
                ascii = "13"; break;
            // je pensais qu'il yen aurait plus....
            // Bon.. ca sert un peu à rien tout ca.. personne n'utilise ces caractères
            default:;
                if ('0' <= caractere && caractere <= '9')
                    sprintf(str, "%d", caractere); // caractereStr est de taille 5 

                sprintf(str, "%d", caractere); // caractereStr est de taille 5 
                ascii = str;
                // mov_if_dest(movRegister, caractereStr);
                // fprintf(out_asm, NT"push %s", caractereStr);
        }
    else 
        ascii = caractereStr;
        
    store_or_jump(jumpBool, o_t, creat_operande_constante_t(ascii, TYPE_CHAR));
    // mov_if_dest_else_push(o_t, creat_operande_constante_t(ascii, TYPE_CHAR));

    // traduit_nombre(ascii, movRegister);
    // fprintf(out_asm, NT"push %d", ascii);
}



static void store_bool(const JumpBool* jumpBool, Operande_et_Type o_t){
    fprintf(out_asm,  N";On va store");

    fprintf(out_asm,  N"et%ld:", jumpBool->jmpFalse);
    mov_if_dest_else_push(o_t, creat_operande_constante_t("0", TYPE_INT));
    fprintf(out_asm,         NT"jmp et%ld", jumpBool->jmpEnd);
    fprintf(out_asm,  N"et%ld:", jumpBool->jmpTrue);
    mov_if_dest_else_push(o_t, creat_operande_constante_t("1", TYPE_INT));
    fprintf(out_asm,  N"et%ld:", jumpBool->jmpEnd);

}

static int isOpLogic(Node* expr){
    return (expr->label == And || expr->label == Or || (expr->label == Unary && expr->byte == '!'));
}

// pour simplifier le code on fera un seul appel à mov $_if_dest dans cette fonction
// on va allouer un tableau de char dans la fonction, et on va le passer à chaque fonction qui devra le remplir avec la source, puis on va appeler la function avec mov(dest,src)
void write_expr(JumpBool* jumpBool, itab_t itab, Node* expr, Operande_et_Type o_t){
// void write_expr(itab_t itab, Node* expr){
    assert (expr); // et epression est bien une expression

        static int debug;
        debug++;

    Type_expr_bool typeExpr;
    int is_bool = setTypeExpr(&typeExpr, expr);
    JumpBool myjumpBool;

    // si la fonction appelante attend un booléen
    if (jumpBool){
        //fprintf(stderr, "what str = %s, num = %d\n", expr->string, expr->number);
            //fprintf(stderr, "\n ;%d %p youhou%ld %d\n",debug, jumpBool, jumpBool->jmpFalse, jumpBool->jmpFalse);
            cpyJumpBool(&myjumpBool, jumpBool);
    }
    // sinon si l'expression qu'on évalue est un booleen 
    else if (is_bool){
        //fprintf(stderr, "\n ;%d is_bool\n",debug);

        initJumpBool(&myjumpBool);
        //fprintf(stderr, "apres init : %ld\n", myjumpBool.jmpFalse);
    }

    switch (expr->label){
        case (Num): 
            fprintf(out_asm, NT";traduit num");

            //fprintf(stderr, "case num : %ld %d\n", jumpBool->jmpFalse, jumpBool->jmpFalse);
            //fprintf(stderr, "\n ;%d %p jumbool  %ld %d\n", debug, jumpBool, jumpBool->jmpFalse, jumpBool->jmpFalse);
            traduit_nombre(jumpBool, expr->number, o_t); 
            break;

        case (Character):  
            fprintf(out_asm, NT";traduit char");
            traduit_caractere(jumpBool, expr->string, o_t);
            break;
        case (Ident):  
            fprintf(out_asm, NT";traduit id");
            traduit_indent(jumpBool, itab, expr->string, o_t);
            break;
        case (AppelFonction): 
            fprintf(out_asm, NT";traduit appel");
            traduit_appelFun_expr(jumpBool, itab, expr, o_t);
            break;
        default:
            if (!isOpLogic(expr)){//(!(expr->label == And || expr->label == Or)){
                Node *ss_expr = FIRSTCHILD(expr);
                for (int i = 0; ss_expr; i++, ss_expr = ss_expr->nextSibling){
                    if (is_bool){
                        JumpBool jumpBoolChild;
                        setJumpBool(&myjumpBool, &jumpBoolChild, typeExpr, i);
                        //fprintf(stderr, "%d default case %ld %ld\n", debug, jumpBoolChild.jmpFalse, myjumpBool.jmpFalse);
                        //fprintf(stdout, "\n ;myjumbool %ld %d\n", myjumpBool.jmpFalse, myjumpBool.jmpFalse);
                        write_expr(NULL, itab, ss_expr, operande_none());
                        // write_expr(&myjumpBool, itab, ss_expr, operande_none());
                    }
                    else 
                        write_expr(NULL, itab, ss_expr, operande_none());
                }
            }
            // boucle for
    }
    switch (expr->label){
        case (Num):          
        case (Character):    
        case (Ident):        
        case (AppelFonction): return;
        case (And):
        case (Or): 
            fprintf(out_asm, NT";traduit or ou and");
            traduit_opLogiqueBool(&myjumpBool, itab, expr, o_t);
            break; 
        case (Order): 
        case (Eq): 
            fprintf(out_asm, NT";traduit relop");
            traduit_opComp(&myjumpBool, expr->string, o_t);
            break; 
        case (Unary):
            if (expr->byte == '!'){
            fprintf(out_asm, NT";traduit not");
                traduit_opLogiqueBool(&myjumpBool, itab, expr, o_t);}
            // traduit_opComp(myjumpBool, NULL, '!', o_t);
            else {
            fprintf(out_asm, NT";traduit unsum");
                traduit_unarySub(jumpBool, expr->byte, o_t);}
            break;
        case (Binary):  
            fprintf(out_asm, NT";traduit calcul");
            traduit_opArithmetique(jumpBool, expr->byte, o_t);
            break;
        default:              assert(0);
    }
    // * le fait que jumpBool est null nous dit que la fonction appelante n'attend pas une expression booléenne mais une valeur quelconque (affectation, arguments, opération arithmétique etc.)
    // * le fait que is_bool est vrai nous dit que la valeur qui doit etre stockée est un booléen
    if (!jumpBool && is_bool){
            fprintf(out_asm, NT";store le res");
            store_bool(&myjumpBool, o_t);}
}

