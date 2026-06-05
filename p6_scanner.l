%option c++ prefix="p6_scanner_" outfile="p6_scanner.cpp"
%option stack noyywrap yylineno 8bit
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

%x X_STRING X_COMMENT X_SPECIAL X_ZERO

%%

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
                        long long v = std::stoll(yytext, NULL, 9);
                        cdk::balanced3_type::value_type bv = (cdk::balanced3_type::value_type)v;
                        if (bv.to_int64() != v) yyerror("Integer overflow.");
                        if (bv.to_int64() == 0) yyerror("Nonary number can't be zero.");
                        yylval.b = new cdk::balanced3_type::value_type(bv);
                        return tBALANCED;
                      }
0[1-9]+               yyerror("Invalid base 9 number.");

0t[-0+]+              {
                        if (yyleng - 1 >= 40) yyerror("Integer overflow.");
                        long long v = 0;

                        for (int i = 2; yytext[i] != '\0'; i++) {
                          v *= 3;

                          if (yytext[i] == '-')
                            v -= 1;
                          else if (yytext[i] == '0')
                            v += 0;
                          else if (yytext[i] == '+')
                            v += 1;
                        }
                        if (v == 0) yyerror("Ternary number can't be zero.");
                        yylval.b = new cdk::balanced3_type::value_type(v);
                        return tBALANCED;
                      }

0t[1-9]               yyerror("Invalid base 3 number.");

0|[1-9][0-9]*         {
                        long long v = std::stoll(yytext, NULL, 10);
                        cdk::balanced3_type::value_type bv = (cdk::balanced3_type::value_type)v;
                        if (bv.to_int64() != v) yyerror("Integer overflow.");
                        yylval.b = new cdk::balanced3_type::value_type(bv);
                        return tBALANCED;
                      }

  /* ====================================================================== */
  /* ====[                           Reais                            ]==== */
  /* ====================================================================== */

(0?\.[0-9]+|[1-9][0-9]*\.[0-9]*|0\.)([Ee]([-+])?[0-9]+)?|[1-9][0-9]*([Ee]([-+])?[0-9]+) {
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
<X_STRING>"\\"        yy_push_state(X_SPECIAL);
<X_STRING>"\""        { 
                        yylval.s = new std::string(strlit.str());
                        strlit.str("");
                        yy_pop_state();
                        return tSTRING;
                      }
<X_STRING>\0          yyerror("NUL not allowed in string literal.");
<X_STRING>\n          yyerror("LF not allowed in string literal.");
<X_STRING>.           strlit << *yytext;

<X_SPECIAL>n          strlit << '\n'; yy_pop_state();
<X_SPECIAL>r          strlit << '\r'; yy_pop_state();
<X_SPECIAL>t          strlit << '\t'; yy_pop_state();
<X_SPECIAL>0          yy_push_state(X_ZERO);
<X_SPECIAL>"\""       strlit << '\"'; yy_pop_state();
<X_SPECIAL>"\\"       strlit << '\\'; yy_pop_state();

<X_SPECIAL>[0-7]{1,3} {
                        unsigned long i = strtoul(yytext, NULL, 8);
                        if (i > 255) yyerror("Invalid octal escape: value out of 8-bit range.");
                        char c = (char)(unsigned char)i;
                        if (c == '\0') yyerror("NUL not allowed in string literal.");
                        strlit << c;
                        yy_pop_state();
                      }
<X_SPECIAL>.          strlit << *yytext; yy_pop_state();

<X_ZERO>"\""          yy_pop_state(); yy_pop_state(); yyless(0);
<X_ZERO>.|\n          ; //-- Ignore string after /0

  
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
