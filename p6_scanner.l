%option c++ prefix="p6_scanner_" outfile="p6_scanner.cpp"
%option stack noyywrap yylineno 8bit debug
%{ 
// make relevant includes before including the parser's tab file
#include <string>
#include <cdk/ast/sequence_node.h>
#include <cdk/ast/expression_node.h>
#include <cdk/ast/lvalue_node.h>
#include "p6_parser.tab.h"

// don't change this
#define yyerror LexerError
%}
%x X_STRING 

%%
yydebug=1; set_debug(1);

"--".*                 ; /* ignore comments */

">="                   return tGE; 
"<="                   return tLE; 
"=="                   return tEQ; 
"!="                   return tNE; 

\'                     yy_push_state(X_STRING); yylval.s = new std::string("");
<X_STRING>\'           yy_pop_state(); return tSTRING;
<X_STRING>\\\'         *yylval.s += yytext + 1;
<X_STRING>\n           yyerror("newline in string");
<X_STRING>.            *yylval.s += yytext;

  /* ====================================================================== */
  /* ====[                  1.1   - Tipos de dados                    ]==== */
  /* ====================================================================== */

"int"                 return tTYPE_INT;
"real"                return tTYPE_REAL;
"string"              return tTYPE_STRING;
"void"                return tTYPE_VOID;

([0-9]*\.[0-9]+|[0-9]+\.[0-9])([Ee]([-+])?[0-9]+)?"T"   {
                         yytext[yyleng-1] = '\0';
                         yylval.t = new cdk::takum3_type::value_type(yytext);
                         return tTAKUM3;
                       }

[0-9]+                 {yylval.b = new cdk::balanced3_type::value_type(std::stoll(yytext, NULL, 10)); return tINTEGER;}

  /* ====================================================================== */
  /* ====[                    Símbolos Globais                        ]==== */
  /* ====================================================================== */

"extern"            return tEXTERNAL;
"forward"           return tFORWARD;
"public"            return tPUBLIC;
"auto"              return tAUTO;

  /* ====================================================================== */
  /* ====[                 Instrução condicional                      ]==== */
  /* ====================================================================== */

"if"                  return tIF; 
"else"                return tELSE;
"elif"                return tELIF;

 /* ======================================================================= */
 /* ====[                           Ciclos                            ]==== */
 /* ======================================================================= */

"while"               return tWHILE;
"stop"                return tSTOP;
"next"                return tNEXT;

 /* ======================================================================= */
 /* ====[                     Impressão e Leitura                     ]==== */
 /* ======================================================================= */

"!"                    return tPRINT;
"!!"                   return tPRINTLN;
"input"                return tREAD;

 /* ======================================================================= */
 /* ====[                          Programa                           ]==== */
 /* ======================================================================= */

"begin"                return tBEGIN; 
"end"                  return tEND;

 /* ======================================================================= */
 /* ====[                          Funções                            ]==== */
 /* ======================================================================= */
 
 "return"              return tRETURN;

 /* ======================================================================= */
 /* ====[                          Tamanhos                           ]==== */
 /* ======================================================================= */

 "sizeof"              return tSIZEOF;

 /* ======================================================================= */
 /* ====[                        Ponteiro Nulo                        ]==== */
 /* ======================================================================= */

 "null"                return tNULL;

 /* ======================================================================= */
 /* ====[                     Indentificadores                        ]==== */
 /* ======================================================================= */

[A-Za-z][A-Za-z0-9]*  {yylval.s = new std::string(yytext); return tIDENTIFIER;}

[-()<>=+*/%;{}.]       return *yytext;

[ \t\n]+               ; /* ignore whitespace */

.                      yyerror("Unknown character");

%%
