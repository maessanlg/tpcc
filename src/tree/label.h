#ifndef LABEL_H
#define LABEL_H

#define FOREACH_LABEL(LABEL) \
        LABEL(Parametre)  \
        LABEL(Affectation)  \
        LABEL(AppelFonction)  \
        LABEL(DeclVarsGlobal)  \
        LABEL(DeclVarsLocal)   \
        LABEL(Declarateurs)  \
        LABEL(DeclVar)  \
        LABEL(DeclFoncts)  \
        LABEL(DeclFonct)  \
        LABEL(EnTeteFonct)  \
        LABEL(Corps)  \
        LABEL(Parametres)  \
        LABEL(ListTypVar)  \
        LABEL(SuiteInstr)  \
        LABEL(Instr)  \
        LABEL(InstrVide)  \
        LABEL(Exp)  \
        LABEL(Arguments)  \
        LABEL(ListExp)  \
        LABEL(Prog)   \
        LABEL(Num)  \
        LABEL(Character)  \
        LABEL(Ident)  \
        LABEL(Order)  \
        LABEL(Eq)  \
        LABEL(And)  \
        LABEL(Or)  \
        LABEL(If)  \
        LABEL(IfElse)  \
        LABEL(Else)  \
        LABEL(While)  \
        LABEL(Return)  \
        LABEL(Static)  \
        LABEL(StaticLocal)  \
        LABEL(Local)  \
        LABEL(Type)  \
        LABEL(Void)  \
        LABEL(Unary)  \
        LABEL(Binary)  \

        

#define GENERATE_ENUM(ENUM) ENUM,
#define GENERATE_STRING(STRING) #STRING,

typedef enum  {
    FOREACH_LABEL(GENERATE_ENUM)
} label_t;



#endif