
%{


#include "tree.h"
#include "tpcas.tab.h"



size_t lineno = 1;
size_t charno = 0;
size_t lexemeno = 1;

static void inc_line();
static void inc_lexem();

static void do_char_act();
static void do_num_act();
static void do_kw_act();
static void do_ow_act();
static void do_byte_act();
static void do_id_act();

%}

%option nounput
%option noinput
%option noyywrap


%x COM

%%


\/\*                            charno+=yyleng; BEGIN COM;

<COM>.                          charno++; 
<COM>\n                         inc_line();

<COM>\*\/                       charno+=yyleng; BEGIN INITIAL;

\/\/.*                          inc_line();

\'\\{0,1}.\'                    do_char_act();return CHARACTER; 

([0-9]*)\.{0,1}[0-9]*           do_num_act();return NUM; 

int|char                        do_kw_act();return TYPE;                                                                                                    
void                            inc_lexem();return VOID; 

static                          inc_lexem();return STATIC;
if                              inc_lexem();return IF;                                                                           
else                            inc_lexem();return ELSE;                                                                 
while                           inc_lexem();return WHILE;                                                                   
return                          inc_lexem();return RETURN;   
"||"                            inc_lexem();return OR;                                                                   
"&&"                            inc_lexem();return AND;  

"=="|"!="                       do_ow_act();return EQ;                                                                                                                                         
"<"|">"|"<="|">="               do_ow_act();return ORDER;    



[-+]                            do_byte_act();return ADDSUB;                                                                                                                 
[*/%]                           do_byte_act();return DIVSTAR;                                                                 
                                                                          

[_a-zA-Z]([_a-z0-9A-Z]){0,63}   do_id_act();return IDENT;   


<<EOF>>                         return 0; // wtf inutile comme                                                                                      


[ \t]                           charno+=yyleng;                                                        
.                               charno++;return *yytext;              
\n                              inc_line();                                              
                                
%%

static void inc_line(){
    lineno ++; 
    charno = 0; 
    lexemeno = 0;
}

static void inc_lexem(){
    lexemeno ++;
    charno+=yyleng;
}

static void do_char_act(){
    inc_lexem();
    strcpy(yylval.character, yytext);
}


static void do_kw_act(){
    inc_lexem();
    strcpy(yylval.key_word, yytext);
}


static void do_num_act(){
    inc_lexem();
    yylval.num = atoi(yytext);
}

static void do_ow_act(){
    inc_lexem();
    strcpy(yylval.op_word, yytext);
}

static void do_byte_act(){
    inc_lexem();
    yylval.byte = *yytext;
}


static void do_id_act(){
    inc_lexem();
    strcpy(yylval.ident, yytext);
}


