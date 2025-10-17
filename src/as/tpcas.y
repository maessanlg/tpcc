
%{
/**
update : variable locale, changement sur a disposition des noeuds local et static
*/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>


#include "tree.h"
#include "label.h"
#include "exit_status.h"

int yylex(void);
int yyerror(Node**, const char *);
extern size_t lineno, charno, lexemeno;


/* on pouvait faire une fonction mais on a choisi un define */
#define DO_NODE_TYPE(type, parent, enfant)  Node n_type = {0};\
                                            Node *new_type  = NULL;\
                                            n_type.label = Type; n_type.string = type; n_type.val = STRING;\
                                            if (!(new_type = addChildIfAbs(parent, n_type))) \
                                                return EXIT_NO_MEM;\
                                            addChild(new_type, enfant);  
%}

%define parse.error verbose
%parse-param {Node **racine}

%union {
    Node *node;

    char character[5];
    char ident[65];
    char op_word[3];
    char key_word[5];

    int num;
    char byte;
}

%type <node> Prog 

%type <node> DeclVarsGlobal DeclVarsLocal DeclFoncts Declarateurs DeclFonct

%type <node> EnTeteFonct Corps Parametres ListTypVar SuiteInstr 

%type <node> Instr Exp TB FB M E T F ListExp Arguments


%token <byte> ADDSUB DIVSTAR
%token <num> NUM
%token <character> CHARACTER
%token <ident> IDENT
%token <op_word> ORDER EQ 
%token <key_word> TYPE

%token AND OR IF ELSE WHILE RETURN STATIC VOID



%expect 1 

%%

Prog:  DeclVarsGlobal DeclFoncts            { 
                                                Node* tree[3];
                                                char values[] = {LABEL, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, Prog, $1, $2)))
                                                    return EXIT_NO_MEM; 
                                                *racine = makeTree(tree, 3);                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                   
    ;                                                                                                                                                                                                                                                                                                                                                                                                                  
DeclVarsGlobal:                                                                                                                                                                                     
       DeclVarsGlobal TYPE Declarateurs ';' {   
                                                DO_NODE_TYPE($2, $1, $3);                    
                                            }                                                                                                                                                                             
    |                                       {   
                                                if (!($$ = makeNodeLabel(DeclVarsGlobal)))
                                                    return EXIT_NO_MEM; 
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                
    ; 
/*                                                                                                                                                                                      
DeclVarsLocal:                                                                                                                                                                                      
 DeclVarsLocal STATIC TYPE Declarateurs ';' {   
                                                Node n_static = {0};
                                                Node *new_static = NULL;

                                                n_static.label = Static; n_static.val = LABEL;
                                                if (!(new_static = addChildIfAbs($1, n_static))) 
                                                    return EXIT_NO_MEM;

                                                DO_NODE_TYPE($3, new_static, $4);
                                            }                                                                                                                                                                                
    |   DeclVarsLocal TYPE Declarateurs ';' {                                                                                                                                                                                                                                                        
                                                DO_NODE_TYPE($2, $1, $3);                                                                                                                                                                                                                                                                                           
                                            }                                                                                                                                                                                
    |                                       {                                                                                       
                                                if (!($$ = makeNodeLabel(DeclVarsLocal)))
                                                    return EXIT_NO_MEM;                                                                                          
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                         
    ;  
*/    
DeclVarsLocal:                                                                                                                                                                                      
 DeclVarsLocal STATIC TYPE Declarateurs ';' {   
                                                /*
                                                Node n_static = {0};
                                                Node *new_static = NULL;

                                                n_static.label = Static; n_static.val = LABEL;
                                                if (!(new_static = addChildIfAbs($1, n_static))) 
                                                    return EXIT_NO_MEM;

                                                DO_NODE_TYPE($3, new_static, $4);
                                                */
                                                DO_NODE_TYPE($3, FIRSTCHILD($1), $4);
                                            }                                                                                                                                                                                
    |   DeclVarsLocal TYPE Declarateurs ';' {                                                                                                                                                                                                                                                        
                                                DO_NODE_TYPE($2, SECONDCHILD($1), $3);                                                                                                                                                                                                                                                                                           
                                                //DO_NODE_TYPE($2, $1, $3);                                                                                                                                                                                                                                                                                           
                                            }                                                                                                                                                                                
    |                                       {   
                                                /*                                                                                    
                                                if (!($$ = makeNodeLabel(DeclVarsLocal)))
                                                    return EXIT_NO_MEM;    
                                                */
                                                ///*
                                                Node* tree[3];
                                                char values[] = {LABEL, LABEL, LABEL, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, DeclVarsLocal, StaticLocal, Local)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);                                                                                      
                                                //*/                                                                                                                                                                                                                      
                                            }                                                                                                                                                                                                                                         
    ;                                                                                                                                                                                                                  
Declarateurs:                                                                                                                                                                                       
       Declarateurs ',' IDENT               {   
                                                addSibling($1, makeNodeString(Ident, $3));
                                            }                                                                                                                                                                               
    |  IDENT                                {   
                                                if (!($$ = makeNodeString(Ident, $1)))
                                                    return EXIT_NO_MEM; 
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                
    ;                                                                                                                                                                                                                                   
DeclFoncts:                                                                                                                                                                                                                 
       DeclFoncts DeclFonct                 {                                                                                                                                                                                                                       
                                                addChild($1, $2);                                                                                                                                                                            
                                            }                                                                                                                                                                   
    |  DeclFonct                            {                                                                                                                                                                                                           
                                                Node* tree[2];
                                                char values[] = {LABEL, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 2, DeclFoncts, $1)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 2);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                           
    ;                                                                                                                                                                               
DeclFonct:                                                                                                                                                                              
       EnTeteFonct Corps                    { 
                                                Node* tree[3];
                                                char values[] = {LABEL, NODE, NODE,0}; 
                                                if (!(fillArrayNode(tree, values, 3, DeclFonct, $1, $2)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    ;                                                                                                                                                                               
EnTeteFonct:                                                                                                                                                                                
       TYPE IDENT '(' Parametres ')'        {   
                                                Node* tree[4];
                                                char values[] = {LABEL, STRING, STRING, NODE,0}; 
                                                if(!(fillArrayNode(tree, values, 6, EnTeteFonct, Type, $1, Ident, $2, $4)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 4);               
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                
    |  VOID IDENT '(' Parametres ')'        {   
                                                Node* tree[4];
                                                char values[] = {LABEL, LABEL, STRING, NODE,0}; 
                                                if (!(fillArrayNode(tree, values, 5, EnTeteFonct, Void, Ident, $2, $4)))
                                                    return EXIT_NO_MEM;  
                                                $$ = makeTree(tree, 4);         
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                
    ;                                                                                                                                                                               
Parametres:                                                                                                                                                                             
       VOID                                 {   
                                                if (!($$ = makeNodeLabel(Void)))
                                                    return EXIT_NO_MEM; 
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                             
    |  ListTypVar                           {   
                                                $$ = $1;
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                             
    ;                                                                                                                                                                               
ListTypVar:                                                                                                                                                                             
       ListTypVar ',' TYPE IDENT            {   /*
                                                Node* tree[3];
                                                char values[] = {NODE, STRING, STRING, 0}; 
                                                if (!(fillArrayNode(tree, values, 5, $1, Type, $3, Ident, $4)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);*/

                                                Node *type = makeNodeString(Type, $3);
                                                $$ = $1;
                                                addChild($$, type);
                                                addChild(type, makeNodeString(Ident, $4));                                                                                                                                                                                                                                     
                                            }                                                                                                                                                                             
    |  TYPE IDENT                           {   /*
                                                Node* tree[3];
                                                char values[] = {LABEL, STRING, STRING, 0}; 
                                                if (!(fillArrayNode(tree, values, 5, ListTypVar, Type, $1, Ident, $2)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);    */      

                                                Node *type = makeNodeString(Type, $1);
                                                $$ = makeNodeLabel(ListTypVar);
                                                addChild($$, type);
                                                addChild(type, makeNodeString(Ident, $2));
                                            }                                                                                                                                                                             
    ;                                                                                                                                                                               
Corps: '{' DeclVarsLocal SuiteInstr '}'     {
                                                Node* tree[3];
                                                char values[] = {LABEL, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, Corps, $2, $3)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    ;                                                                                                                                                                                                       
SuiteInstr:                                                                                                                                                                                                         
       SuiteInstr Instr                     {
                                                if ($2->label == InstrVide) ; //free($2) ;
                                                else                        addChild($1, $2);
                                            }                                                                                                                                                                             
    |                                       {                                                                                       
                                                if(!($$ = makeNodeLabel(SuiteInstr)))
                                                    return EXIT_NO_MEM;                                           
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                                       
    ;                                                                                                                                                                                                       
Instr:                                                                                                                                                                                                      
       IDENT '=' Exp ';'                    {
                                                Node* tree[3];
                                                char values[] = {LABEL, STRING, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, Affectation, Ident, $1, $3)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  IF '(' Exp ')' Instr                 {
                                                Node* tree[3];
                                                char values[] = {LABEL, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, If, $3, $5)))
                                                    return EXIT_NO_MEM;  
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  IF '(' Exp ')' Instr ELSE Instr      {                                                                                                                                                                                   
                                                Node* tree[4];
                                                char values[] = {LABEL, NODE, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, IfElse, $3, $5, $7)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 4);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  WHILE '(' Exp ')' Instr              {   
                                                Node* tree[3];
                                                char values[] = {LABEL, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, While, $3, $5)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   
    |  IDENT '(' Arguments  ')' ';'         { // transormer ce truc en appel de fonction  !!!!!!!!!
                                                Node* tree[3];
                                                char values[] = {LABEL, STRING, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, AppelFonction, Ident, $1, $3)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  RETURN Exp ';'                       {
                                                Node* tree[2];
                                                char values[] = {LABEL, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 2, Return, $2)))
                                                    return EXIT_NO_MEM;  
                                                $$ = makeTree(tree, 2);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  RETURN ';'                           {
                                                if (!($$ = makeNodeLabel(Return)))
                                                    return EXIT_NO_MEM; 
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  '{' SuiteInstr '}'                   {
                                                $$ = $2;
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                
    |  ';'                                  {                                                                           
                                                if (!($$ = makeNodeLabel(InstrVide)))
                                                    return EXIT_NO_MEM; 
                                                                                                                                                                                                                                                                                     
                                            }                                                                                                                                                                                                                                                           
    ;                                                                                                                                                                                                                                                                                                                                                                               
Exp :  Exp OR TB                            {                                                                                                                                                                                                                                                                                                                                                                                                     
                                                Node* tree[3];
                                                char values[] = {LABEL, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, Or, $1, $3)))
                                                    return EXIT_NO_MEM;  
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                                                                                                                                                                            
    |  TB                                   {                                                                                                                                                                                              
                                                $$ = $1;                                                                                                                                                                     
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                                                                                                                                                                     
    ;                                                                                                                                                                                                           
TB  :  TB AND FB                            {                                                                              
                                                Node* tree[3];
                                                char values[] = {LABEL, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, And, $1, $3)))
                                                    return EXIT_NO_MEM;  
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                              
    |  FB                                   {                                                                              
                                                $$ = $1;                         
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                       
    ;                                                                                                                                                                                                           
FB  :  FB EQ M                              {                                                                              
                                                Node* tree[3];
                                                char values[] = {STRING, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, Eq, $2, $1, $3)))
                                                    return EXIT_NO_MEM;  
                                                $$ = makeTree(tree, 3);       
                                                                                                                                                                                                                                                                                          
                                            }                                                                              
    |  M                                    {                                                                              
                                                $$ = $1;
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                       
    ;                                                                                                                                                                                                           
M   :  M ORDER E                            {                                                                              
                                                Node* tree[3];
                                                char values[] = {STRING, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, Order, $2, $1, $3)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);     
                                                                                                                                                                                                                                                                                          
                                            }                                                                              
    |  E                                    {                                                                              
                                                $$ = $1;                                           
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                            
    ;                                                                                                                                                                                                           
E   :  E ADDSUB T                           {                                                                              
                                                Node* tree[3];
                                                char values[] = {BYTE, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, Binary, $2, $1, $3)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                              
    |  T                                    {                                                                              
                                                $$ = $1;                     
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                       
    ;                                                                                                                                                                                                           
T   :  T DIVSTAR F                          {                                                                              
                                                Node* tree[3];
                                                char values[] = {BYTE, NODE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, Binary, $2, $1, $3)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);       
                                                                                                                                                                                                                                                                                          
                                            }                                                                              
    |  F                                    {                                                                              
                                                $$ = $1;                   
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                       
    ;                                                                                                                                                                              
F   :  ADDSUB F                             {
                                                Node* tree[2];
                                                char values[] = {BYTE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, Unary, $1, $2)))
                                                    return EXIT_NO_MEM;   
                                                $$ = makeTree(tree, 2);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  '!' F                                {
                                                Node* tree[2];
                                                char values[] = {BYTE, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 3, Unary, '!', $2)))
                                                    return EXIT_NO_MEM;   
                                                $$ = makeTree(tree, 2);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  '(' Exp ')'                          {
                                                $$ = $2;     
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  NUM                                  {
                                                if (!($$ = makeNodeNumber(Num, $1)))
                                                    return EXIT_NO_MEM;     
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  CHARACTER                            {
                                                if (!($$ = makeNodeString(Character, $1)))
                                                    return EXIT_NO_MEM;               
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  IDENT                                {
                                                if (!($$ = makeNodeString(Ident, $1)))
                                                    return EXIT_NO_MEM;          
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |  IDENT '(' Arguments  ')'             {
                                                Node* tree[3];
                                                char values[] = {LABEL, STRING, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 4, AppelFonction, Ident, $1, $3)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 3);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    ;                                                                                                                                                                               
Arguments:                                                                                                                                                                              
       ListExp                              {
                                                Node* tree[2];
                                                char values[] = {LABEL, NODE, 0}; 
                                                if (!(fillArrayNode(tree, values, 2, Arguments, $1)))
                                                    return EXIT_NO_MEM; 
                                                $$ = makeTree(tree, 2);
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    |                                       {
                                                if (!($$ = makeNodeLabel(Arguments)))
                                                    return EXIT_NO_MEM;
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                              
    ;
ListExp: 
       ListExp ',' Exp                      {                                                                              
                                                addSibling($1, $3);                                                   
                                            }                                                                              
    |  Exp                                  {                                                            
                                                $$ = $1;                          
                                                                                                                                                                                                                                                                                          
                                            }                                                                                                                                                                                                                                                       
    ;                                                                                                                                                                               
%%                                                                                                                                                                              


int yyerror(Node** racine, const char * s){
    fprintf(stderr, "%ld:%ld:%ld %s\n", lineno, lexemeno, charno, s);
    return 0;
}
