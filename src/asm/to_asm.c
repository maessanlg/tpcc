#include <stdio.h>
#include <assert.h>
#include <stdbool.h>

#include "eval_utils.h"
#include "tree.h"
#include "label.h"
#include "table_symbole.h"
#include "symbole.h"
#include "asm_expr.h"
#include "to_asm_utils.h"
#include "asm_appelFun.h"
#include "asm_builtin.h"



FILE* out_asm;

typedef struct {
    itab_t itabFun;
    Type_t typeFun;
} FunInfo;


extern const Registres_t param_registers[];
// instruction
static void write_if(FunInfo, Node* ifNode);
static void write_ifElse(FunInfo funInfo, Node* ifElseNode);
static void write_return(FunInfo, Node* returnNode);
static void write_affectation(itab_t itab, Node* returnNode);
static void write_instr(FunInfo, Node* instr);
static void traduit_suiteInstr(FunInfo funInfo, Node* suiteInstrNode);
// forme asm 
static void write_entete(itab_t itab);
static void write_end(itab_t itab);


static void write_affectation(itab_t itab, Node* affNode){
    assert(affNode->label == Affectation);


    Symbol* symbole = getSymbolInScope(itab, FIRSTCHILD(affNode)->string);
    int adr     = getAdresseRelative(symbole);
    Type_t type = getSymbolType(symbole);

    const char *base = getBaseAlloc(symbole);
    char str_adresse_lval[100];
    sprintf(str_adresse_lval, "[%s + %d]", base, adr);  
    write_expr(NULL, itab, SECONDCHILD(affNode), creat_operande_memory_t(str_adresse_lval, type));
}

static void write_return(FunInfo funInfo, Node* returnNode ){
    assert(returnNode->label == Return);
    if (!FIRSTCHILD(returnNode))
        return;
    write_expr(NULL, funInfo.itabFun, FIRSTCHILD(returnNode), creat_operande_registre_t(RAX, funInfo.typeFun));
    write_end(funInfo.itabFun);
    
}

static void write_while(FunInfo funInfo, Node* whileNode){
    assert(whileNode->label == While);

    JumpBool jumpBool;
    initJumpBool(&jumpBool);


    fprintf(out_asm,  N"et%ld:", jumpBool.jmpEnd); 

    write_expr(&jumpBool, funInfo.itabFun, FIRSTCHILD(whileNode), creat_operande_registre_t(RAX, funInfo.typeFun));
    fprintf(out_asm,  N"et%ld:", jumpBool.jmpTrue);
    write_instr(funInfo, SECONDCHILD(whileNode));

    // le nom est pas tres parlant
    fprintf(out_asm,  NT"jmp et%ld", jumpBool.jmpEnd); 
    fprintf(out_asm,  N"et%ld:", jumpBool.jmpFalse);
}

static void write_if(FunInfo funInfo, Node* ifNode){
    assert(ifNode->label == If);

    JumpBool jumpBool;
    initJumpBool(&jumpBool);


    write_expr(&jumpBool, funInfo.itabFun, FIRSTCHILD(ifNode), creat_operande_registre_t(RAX, funInfo.typeFun));
    fprintf(out_asm,  N"et%ld:", jumpBool.jmpTrue);
    write_instr(funInfo, SECONDCHILD(ifNode));


    fprintf(out_asm,  N"et%ld:", jumpBool.jmpFalse);

}

// un peu de duplication de code
static void write_ifElse(FunInfo funInfo, Node* ifNode){
    assert(ifNode->label == IfElse);

    JumpBool jumpBool;
    initJumpBool(&jumpBool);

    // identique
    write_expr(&jumpBool, funInfo.itabFun, FIRSTCHILD(ifNode), creat_operande_registre_t(RAX, funInfo.typeFun));
    fprintf(out_asm,  N"et%ld:", jumpBool.jmpTrue);
    write_instr(funInfo, SECONDCHILD(ifNode));

    fprintf(out_asm,  NT"jmp et%ld", jumpBool.jmpEnd);

    fprintf(out_asm,  N"et%ld:", jumpBool.jmpFalse);

    write_instr(funInfo, THIRDCHILD(ifNode));

    fprintf(out_asm,  N"et%ld:", jumpBool.jmpEnd);
}

static void write_instr(FunInfo funInfo, Node* instr){


    switch (instr->label){
        case (Affectation):
            write_affectation(funInfo.itabFun, instr);
            break;
        case (If):
            write_if(funInfo, instr);
            break;
        case (While):
            write_while(funInfo, instr);
            break;
        case (IfElse):;
            write_ifElse(funInfo, instr);
            break;
        case (AppelFonction):;
            write_appelFun_instr(funInfo.itabFun, instr);
            break;
        case (Return):
            write_return(funInfo, instr);
            break;
        case (SuiteInstr):
            traduit_suiteInstr(funInfo, instr);
            break;
        case (InstrVide): // on a mis ca pour être exaustif dans les instr, mais ne fait rien 
            break;
        default:assert(0);
    }
}

static int getAllocSizeAligned(int espace){
    if ((espace % 8) == 0)
        return espace;
    return espace  -  8 + (espace % 8);   // modulo négatif 
}

// est ce que l'espace reservé doit être un muliple de 8 ? de 16 ? pour faciliter le reste des instr ? 
// en lisant compiler explorer, on part du principe que oui
static void reserve_espace_bloc(itab_t itab){
    int espace = get_sizeAllocated(itab);
    fprintf(out_asm, 
        NT";reserve l'espace pour les paramètres"
        NT"add   rsp, %d",   getAllocSizeAligned(espace)
    );
}

static void libere_espace_bloc(itab_t itab){
    int espace = get_sizeAllocated(itab);
    fprintf(out_asm, 
        NT";libère l'espace pour les paramètres"
        NT"sub   rsp, %d", getAllocSizeAligned(espace)
    );
}

static void write_entete(itab_t itab){
    fprintf(out_asm, 
        N
        NT"push rbp"
        NT"mov rbp, rsp"
        N
    );
    reserve_espace_bloc(itab);
}

static void write_end(itab_t itab){

    libere_espace_bloc(itab);
    fprintf(out_asm, 
        NT"pop rbp"
        NT"ret"
        NN NN
    );
    
}



// todo
static void traduit_suiteInstr(FunInfo funInfo, Node* suiteInstrNode){
    assert(suiteInstrNode->label == SuiteInstr);

    Node *instr = FIRSTCHILD(suiteInstrNode);
    for (; instr; instr=instr->nextSibling){
        write_instr(funInfo, instr);
    }
}


// ne fait rien
static void traduit_locVars(itab_t itab, Node* declVarsLocalNode){
    assert(declVarsLocalNode->label == DeclVarsLocal);
    
}

static void traduit_corps(FunInfo funInfo, Node* corpsNode){
    assert(corpsNode->label == Corps);

    traduit_locVars(funInfo.itabFun, FIRSTCHILD(corpsNode));
    traduit_suiteInstr(funInfo, SECONDCHILD(corpsNode));
    fprintf(out_asm, N);
}

// cf cours pour faires bon mov 
static void traduit_signature(itab_t itab, Node* signatureNode){
    assert(signatureNode->label == ListTypVar || signatureNode->label == Void);

    if (signatureNode->label == Void)
        return;
    
    const char* registre;
    Node* typeParam = FIRSTCHILD(signatureNode);
    int i_param = 0;
    for (;typeParam && param_registers[i_param]; typeParam = typeParam->nextSibling, i_param++){
        Symbol* symbole = getSymbolInScope(itab, FIRSTCHILD(typeParam)->string);
        int adr         = getAdresseRelative(symbole);
        Type_t type     = getSymbolType(symbole);

        registre = getRegistreByType(creat_operande_registre_t(param_registers[i_param], type));

        // mettre le registre sur la pile
        fprintf(out_asm, 
            NT"mov [rbp + %d], %s", adr, registre // pas d'extension de signe necessaire car le signe est déjà étendu quand il est mis dans le registre
        );
    }
}


// on va devoir analyser les pârametres, et les push sur la pile, et récupérer ceux qui sont déjà sur la pile
// creer une etiquette pour le nom de la fonction
// valeur de retour mov sur rax donc rien a faire pour le type de retour normalement 
static void traduit_enTete(FunInfo* funInfo, Node* enTeteNode){
    assert(enTeteNode->label == EnTeteFonct);

    char *name = SECONDCHILD(enTeteNode)->string;
    Symbol *funSym = getFunSymbol(name);
    itab_t itab = getFunIdTable(funSym);

    // set funInfo
    funInfo->itabFun = itab;
    funInfo->typeFun = getSymbolType(funSym);

    fprintf(out_asm, NN"fct_%s:", name);
    write_entete(itab);

    // ecrire une etiquette
    traduit_signature(itab, THIRDCHILD(enTeteNode));

}



static void traduit_declFonct(Node* declFonctNode){
    assert(declFonctNode->label == DeclFonct);

    FunInfo funInfo;
    traduit_enTete(&funInfo, FIRSTCHILD(declFonctNode));
    traduit_corps(funInfo, SECONDCHILD(declFonctNode));


    write_end(funInfo.itabFun);

}





static void traduit_declFoncts(Node* declFonctsNode){
    assert(declFonctsNode->label == DeclFoncts);

    Node *declFonct = FIRSTCHILD(declFonctsNode);
    for (; declFonct ; declFonct=declFonct->nextSibling){//, itab++){
        traduit_declFonct(declFonct);
    }
}




static void traduit_globVars(Node* progNode){
    assert(progNode->label == DeclVarsGlobal);

    fprintf(out_asm, 
        "section .bss"
        NT BASE_STATIQUE": resb %d", get_sizeAllocated(-1)
    );

}





static void traduit_prog(Node* racine){
    assert(racine->label == Prog);

    traduit_declFoncts(SECONDCHILD(racine));
}



static void traduit_start(void){

    fprintf(out_asm, 
        N"global _start"
        N"section .text"
        N"_start:"
        );
    fprintf(out_asm, 
        NT"call fct_main"
        NT"mov   rdi, rax"
        NT"mov   rax, 60"
        NT"syscall"
        NN
        );

    
}



void compile(Node* racine){

    out_asm = fopen("_anonymous.asm", "w");

    traduit_globVars(FIRSTCHILD(racine));

    traduit_start();

    traduit_prog(racine);

    ecrit_builtin();

    fclose(out_asm);
}
