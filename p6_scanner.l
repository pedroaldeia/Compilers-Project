%option c++ prefix="p6_scanner_" outfile="p6_scanner.cpp"
%option stack noyywrap yylineno 8bit debug
%{ 
// make relevant includes before including the parser's tab file
#include <string>
#include <vector>
#include <sstream>
#include <cdk/ast/sequence_node.h>
#include <cdk/ast/expression_node.h>
#include <cdk/ast/lvalue_node.h>
#include "p6_parser.tab.h"

static std::ostringstream strlit;

// don't change this
#define yyerror LexerError
%}

%x X_STRING X_COMMENT X_SPECIAL X_ZERO X_STRING_COMMENT


%%
yydebug=1; set_debug(1);

  /* ====================================================================== */
  /* ====[                          COMMENTS                          ]==== */
  /* ====================================================================== */

"//".*$                /* match the whole line (it is ignored) */

"/*"                   yy_push_state(X_COMMENT);
<X_COMMENT>"*/"        yy_pop_state();
<X_COMMENT>"/*"        yy_push_state(X_COMMENT);
<X_COMMENT>.|"\n"      ;  /* ignore inside comments */


  /* ====================================================================== */
  /* ====[                       Tipos de dados                       ]==== */
  /* ====================================================================== */

"int"                 return tTYPE_INT;
"real"                return tTYPE_REAL;
"string"              return tTYPE_STRING;
"void"                return tTYPE_VOID;

  /* ====================================================================== */
  /* ====[                         Inteiros                           ]==== */
  /* ====================================================================== */
  
0[0-8]+               { 
                        yylval.b = new cdk::balanced3_type::value_type(std::stoll(yytext, NULL, 9));
                        return tBALANCED;
                      }
0[1-9]+               yyerror("Invalid base 9 number.");

0t[-0+]*              { 
                        yylval.b = new cdk::balanced3_type::value_type(std::stoll(yytext, NULL, 3));
                        return tBALANCED;
                      }
0t[1-9]               yyerror("Invalid base 3 number.");

0|[1-9][0-9]*         {
                        yylval.b = new cdk::balanced3_type::value_type(std::stoll(yytext, NULL, 10)); 
                        return tBALANCED;
                      }

  /* ====================================================================== */
  /* ====[                           Reais                            ]==== */
  /* ====================================================================== */

([0-9]*\.[0-9]+|[0-9]+\.[0-9])([Ee]([-+])?[0-9]+)?|[0-9]+([Ee]([-+])?[0-9]+) {
                         yytext[yyleng-1] = '\0';
                         yylval.t = new cdk::takum3_type::value_type(yytext);
                         return tTAKUM;
                       }

  /* ====================================================================== */
  /* ====[                    Símbolos Globais                        ]==== */
  /* ====================================================================== */

"extern"            return tEXTERN;
"forward"           return tFORWARD;
"public"            return tPUBLIC;
"auto"              return tTYPE_AUTO;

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

"!!"                   return tPRINTLN;
"!"                    return tPRINT;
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

[A-Za-z][A-Za-z0-9]*  {yylval.s = new std::string(yytext); return tID;}
 

 /* ====================================================================== */
 /* ====[              2.7.3 - Cadeias de caracteres                 ]==== */
 /* ====================================================================== */

"\""                  yy_push_state(X_STRING);
<X_STRING>"\\0"       yy_push_state(X_ZERO);
<X_STRING>"\\"        yy_push_state(X_SPECIAL);
<X_STRING>"\""        { 
                        yylval.s = new std::string(strlit.str());
                        strlit.str("");
                        yy_pop_state();
                        return tSTRING;
                      }
<X_STRING>"\""[[:space:]]"\"" ; // Ignore double quotes (concatenation of consecutive strings)
<X_STRING>"\""[[:space:]]"/*" yy_push_state(X_STRING_COMMENT); yy_push_state(X_COMMENT);
<X_STRING>.                   strlit << *yytext;

<X_SPECIAL>n          strlit << '\n'; yy_pop_state();
<X_SPECIAL>r          strlit << '\r'; yy_pop_state();
<X_SPECIAL>t          strlit << '\t'; yy_pop_state();
<X_SPECIAL>"\""       strlit << '\"';  yy_pop_state();
<X_SPECIAL>"\\"       strlit << '\\'; yy_pop_state();

<X_SPECIAL>[0-7]{1,3} {
                        strlit << (char)(unsigned char)strtoul(yytext, NULL, 8);
                          yy_pop_state();
                        }
<X_SPECIAL>.          strlit << *yytext; yy_pop_state();

<X_STRING_COMMENT>[[:space:]]"\"" yy_pop_state(); // Ignore from end of comment to start of consecutive string 
<X_STRING_COMMENT>.|\n            yy_pop_state(); yy_pop_state(); // Leave string construction because there is no consecutive string

<X_ZERO>"\""                yy_pop_state(); yyless(0);
<X_ZERO>"\""[[:space:]]"\"" ; //-- Ignore double quotes (concatenation of consecutive strings)
<X_ZERO>"\""[[:space:]]"/*" yy_push_state(X_STRING_COMMENT); yy_push_state(X_COMMENT);
<X_ZERO>.|\n                ; //-- Ignore string after /0

  
  /* ====================================================================== */
  /* ====[                  Operadores de Expressões                  ]==== */
  /* ====================================================================== */

"->"                   return tARROW;
">="                   return tGE; 
"<="                   return tLE; 
"=="                   return tEQ; 
"!="                   return tNE; 
"&&"                   return tAND; 
"||"                   return tOR; 

[(){}\[\]]             return *yytext;
[-+?]                  return *yytext;
"~"                    return *yytext;
[*/%]                  return *yytext;
[<>]                   return *yytext;
[=;,]                  return *yytext; //TODO: check if \. should be here


  /* ====================================================================== */
  /* ====[                      Espaços Brancos                       ]==== */
  /* ====================================================================== */

[ \t\n\r]+             ; /* ignore whitespace */

  
  /* ====================================================================== */
  /* ====[                 Caracteres Não Reconhecidos                ]==== */
  /* ====================================================================== */

.                      yyerror("Unknown character");

%%
