%{
//-- don't change *any* of these: if you do, you'll break the compiler.
#include <algorithm>
#include <memory>
#include <cstring>
#include <cdk/compiler.h>
#include <cdk/types/types.h>
#include ".auto/all_nodes.h"
#define LINE                         compiler->scanner()->lineno()
#define yylex()                      compiler->scanner()->scan()
#define yyerror(compiler, s)         compiler->scanner()->error(s)
//-- don't change *any* of these --- END!

#define EMPTY (new cdk::sequence_node(LINE))
%}

%parse-param {std::shared_ptr<cdk::compiler> compiler}

%union {
  //--- don't change *any* of these: if you do, you'll break the compiler.
  YYSTYPE() : type(cdk::primitive_type::create(0, cdk::TYPE_VOID)) {}
  ~YYSTYPE() {}
  YYSTYPE(const YYSTYPE &other) { *this = other; }
  YYSTYPE& operator=(const YYSTYPE &other) { type = other.type; return *this; }

  std::shared_ptr<cdk::basic_type> type;        /* expression type */
  //-- don't change *any* of these --- END!

  int                                i;          /* integer value */
  cdk::takum3_type::value_type      *t;          /* takum3 value  */
  cdk::balanced3_type::value_type   *b;          /* balanced3 value */
  std::string                       *s;          /* symbol name or string literal */
  cdk::basic_node                   *node;       /* node pointer */
  cdk::sequence_node                *sequence;
  cdk::expression_node              *expression; /* expression nodes */
  cdk::lvalue_node                  *lvalue;
};

%token <i> tINTEGER
%token <d> tREAL
%token <s> tID tSTRING
%token tTYPE_VOID tTYPE_STRING tTYPE_REAL tTYPE_INT
%token tRETURN tEXTERN tFORWARD tTYPE_AUTO tPUBLIC
%token tIF tELSE tELIF
%token tWHILE tSTOP tNEXT
%token tPRINT tPRINTLN tREAD
%token tBEGIN tEND
%token tSIZEOF tNULL

%nonassoc tIFX
%nonassoc tELSE

%right '='
%left tGE tLE tEQ tNE '>' '<'
%left '+' '-'
%left '*' '/' '%'
%nonassoc tUNARY

%type <node> stmt prp6ram
%type <sequence> stmts
%type <expression> expr
%type <lvalue> lval

%type <sequence> decls
%type <node>     decl vardec fundecl fundef elif opt_exprs exprs

%{
//-- The rules below will be included in yyparse, the main parsing function.
%}
%%

prp6ram :  tBEGIN stmts tEND { 
     //-- compiler->ast(new p6::prp6ram_node(LINE, $2)); 
     }
        ;

decls :              decl { $$ = new cdk::sequence_node(LINE, $1); }
             | decls decl { $$ = new cdk::sequence_node(LINE, $2, $1); }
             ;

decl  : vardec { $$ = $1; }
             | fundecl    { $$ = $1; }
             | fundef     { $$ = $1; }
             ;

vardec       : tEXTERN  data_type  tID                      { 
                    $$ = new p6::variable_declaration_node(LINE, tEXTERN,  $2, *$3, nullptr); 
               }
             | tPUBLIC  opt_data_type  tID  opt_initializer { 
                    $$ = new p6::variable_declaration_node(LINE, tPUBLIC,  $2, *$3, $4); 
               }
             | tFORWARD data_type tID                       { 
                    $$ = new p6::variable_declaration_node(LINE, tFORWARD,  $2, *$3, $4); 
               }
             | data_type  tID  opt_initializer              { 
                    $$ = new p6::variable_declaration_node(LINE, tPRIVATE, $1, *$2, $3); 
               }
             | tTYPE_AUTO identifiers '=' expressions 
             {
               $$ = new p6::variable_declaration_node(LINE, tPUBLIC,  *$3, new p6::tuple_node(LINE, $5));
               delete $3;
             }
             | tTYPE_AUTO identifiers '=' expressions 
             {
               $$ = new p6::variable_declaration_node(LINE, tPRIVATE, *$2, new p6::tuple_node(LINE, $4));
               delete $2;
             }
             ;

vardecs      : vardec ';'         { $$ = new cdk::sequence_node(LINE, $1);     }
             | vardecs vardec ';' { $$ = new cdk::sequence_node(LINE, $2, $1); }
             ;

identifiers  : tID { $$ = new std::vector<std::string>(); $$->push_back(*$1); delete $1; }
	          | identifiers ',' tID { $$ = $1; $$->push_back(*$3); delete $3; }
             ;
             
data_type    : tTYPE_STRING                     { $$ = cdk::primitive_type::create(4, cdk::TYPE_STRING);  }
             | tTYPE_INT                        { $$ = cdk::primitive_type::create(4, cdk::TYPE_INT);     }
             | tTYPE_REAL                       { $$ = cdk::primitive_type::create(8, cdk::TYPE_DOUBLE);  }
             | tTYPE_POINTER '[' data_type ']'  { $$ = cdk::reference_type::create(4, $3); }
             | tTYPE_POINTER '<' tTYPE_AUTO '>' { $$ = cdk::reference_type::create(4, nullptr); }
             ;
       
opt_initializer  : /* empty */         { $$ = nullptr; /* must be nullptr, not NIL */ }
                 | '=' expression      { $$ = $2; }
                 ;
       
void_type   : tTYPE_VOID { $$ = cdk::primitive_type::create(0, cdk::TYPE_VOID);   }
            ;
             
fundecl  :          data_type  tID '(' argdecs ')' { $$ = new p6::function_declaration_node(LINE, tPRIVATE, $1, *$2, $4); }
         | tPUBLIC  data_type  tID '(' argdecs ')' { $$ = new p6::function_declaration_node(LINE, tPUBLIC,  $2, *$3, $5); }
         |          tTYPE_AUTO tID '(' argdecs ')' { $$ = new p6::function_declaration_node(LINE, tPRIVATE, nullptr, *$2, $4); }
         | tPUBLIC  tTYPE_AUTO tID '(' argdecs ')' { $$ = new p6::function_declaration_node(LINE, tPUBLIC,  nullptr, *$3, $5); }
         |          void_type  tID '(' argdecs ')' { $$ = new p6::function_declaration_node(LINE, tPRIVATE, $1, *$2, $4); }
         | tPUBLIC  void_type  tID '(' argdecs ')' { $$ = new p6::function_declaration_node(LINE, tPUBLIC,  $2, *$3, $5); }
         ;

fundef   :         data_type  tID '(' argdecs ')' block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $1, *$2, $4, $6); }
         | tPUBLIC data_type  tID '(' argdecs ')' block { $$ = new p6::function_definition_node(LINE, tPUBLIC,  $2, *$3, $5, $7); }
         |         tTYPE_AUTO tID '(' argdecs ')' block { $$ = new p6::function_definition_node(LINE, tPRIVATE, nullptr, *$2, $4, $6); }
         | tPUBLIC tTYPE_AUTO tID '(' argdecs ')' block { $$ = new p6::function_definition_node(LINE, tPUBLIC,  nullptr, *$3, $5, $7); }
         |         void_type  tID '(' argdecs ')' block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $1, *$2, $4, $6); }
         | tPUBLIC void_type  tID '(' argdecs ')' block { $$ = new p6::function_definition_node(LINE, tPUBLIC,  $2, *$3, $5, $7); }
         ;

argdecs  : /* empty */         { $$ = new cdk::sequence_node(LINE);  }
         |             argdec  { $$ = new cdk::sequence_node(LINE, $1);     }
         | argdecs ',' argdec  { $$ = new cdk::sequence_node(LINE, $3, $1); }
         ;

argdec   : data_type tID { $$ = new p6::variable_declaration_node(LINE, tPRIVATE, $1, *$2, nullptr); }
         ;

return   : tRETURN             ';' { $$ = new p6::return_node(LINE, nullptr); }
         | tRETURN expressions ';' { $$ = new p6::return_node(LINE, new p6::tuple_node(LINE, $2)); }
         ;
             
stmts : stmt       { $$ = new cdk::sequence_node(LINE, $1); }
      | stmts stmt { $$ = new cdk::sequence_node(LINE, $2, $1); }
      ;

stmt : expr ';'                         { $$ = new p6::evaluation_node(LINE, $1); }

     /* PRINTING */
     | expr tPRINT                      { $$ = new p6::print_node(LINE, $1, false) }
     | expr tPRINTLN                    { $$ = new p6::print_node(LINE, $1, true) }
     
     /* CYCLES */
     | tWHILE '(' expr ')' stmt         { $$ = new p6::while_node(LINE, $3, $5); }
     | tNEXT                            { $$ = new p6::next_node(LINE); }
     | tNEXT tINTEGER                   { $$ = new p6::next_node(LINE, $3); }
     | tSTOP                            { $$ = new p6::stop_node(LINE);  }
     | tSTOP tINTEGER                   { $$ = new p6::stop_node(LINE, $3);  }

     | '(' tRETURN ')'                  { $$ = new p6::return_node(LINE, nullptr); }
     | '(' tRETURN expression ')'       { $$ = new p6::return_node(LINE, $3);      }

     /* CONDITIONS */
     | tIF '(' expr ')' stmt %prec tIFX { $$ = new p6::if_node(LINE, $3, $5); }
     | tIF '(' expr ')' stmt elif       { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
    
     /* BLOCKS */
     | '{' stmts '}'                    { $$ = $2; }
     ;

elif : tELIF '(' expr ')' elif          { $$ = new p6::if_else_node(LINE, $3, $5); } 
     | tELSE stmt                       { $$ = $2; }
     | tELIF '(' expr ')' stmt          { $$ = new p6::if_else_node(LINE, $3, $5); }

expr : 
     /* EXPRESSION DELIMITERS */
      '(' expr ')'          { $$ = $2; }
     
     /* NUMBERS AND STRINGS */
     | tINTEGER              { $$ = new cdk::balanced3_node(LINE, $1); }
     | tREAL                 { $$ = new cdk::takum3_node(LINE, $1); }
     | tSTRING               { $$ = new cdk::string_node(LINE, *$1); delete $1; }
     | tNULL                 { $$ = new p6::null_node(LINE); }
     
     /* UNARY EXPRESSIONS */
     | '-' expr %prec tUNARY { $$ = new cdk::unary_minus_node(LINE, $2); } // TODO:check
     | '+' expr %prec tUNARY { $$ = new cdk::unary_plus_node(LINE, $2); }
     | '~' expr %prec tUNARY { $$ = new cdk::not_node(LINE, $3); }

     /* ARITHMETIC EXPRESSIONS */
     | expr '+' expr         { $$ = new cdk::add_node(LINE, $1, $3); }
     | expr '-' expr         { $$ = new cdk::sub_node(LINE, $1, $3); }
     | expr '*' expr         { $$ = new cdk::mul_node(LINE, $1, $3); }
     | expr '/' expr         { $$ = new cdk::div_node(LINE, $1, $3); }
     | expr '%' expr         { $$ = new cdk::mod_node(LINE, $1, $3); }

     /* Lp6ICAL EXPRESSIONS */
     | expr '<' expr         { $$ = new cdk::lt_node(LINE, $1, $3); }
     | expr '>' expr         { $$ = new cdk::gt_node(LINE, $1, $3); }
     | expr tGE expr         { $$ = new cdk::ge_node(LINE, $1, $3); }
     | expr tLE expr         { $$ = new cdk::le_node(LINE, $1, $3); }
     | expr tNE expr         { $$ = new cdk::ne_node(LINE, $1, $3); }
     | expr tEQ expr         { $$ = new cdk::eq_node(LINE, $1, $3); }

     /* MORE Lp6ICAL EXPRESSIONS */
     | expr tAND expr        { $$ = new cdk::and_node(LINE, $1, $3); }
     | expr tOR expr         { $$ = new cdk::or_node (LINE, $1, $3); }

     /* LEFT VALUES */
     | lval                  { $$ = new cdk::rvalue_node(LINE, $1); }
     | lval '=' expr         { $$ = new cdk::assignment_node(LINE, $1, $3); }
     
     /* ASSIGNMENTS */
     | lvalue '=' expr       { $$ = new cdk::assignment_node(LINE, $1, $3); }
     
     /* INPUT */
     | tREAD                 { $$ = new p6::read_node(LINE); }

     /* SIZE */
     | tSIZEOF expr          { $$ = new p6::sizeof_node(LINE, $2); }

     /* FUNCTION CALLS */
     | expr '(' opt_exprs ')'{ $$ = new p6::function_call_node(LINE, $1, $3); }
     ;

expression //TODO: CHECK FOR STUFF LIKE THIS IN P6 (bellow is a part of TIL implementation)
                /* OTHER EXPRESSION */
                | '(' expression opt_expressions ')'  { $$ = new p6::function_call_node(LINE, $2, $3); }
                | '(' '@'        opt_expressions ')'  { $$ = new p6::function_call_node(LINE, nullptr, $3); }
                /* OTHER EXPRESSION */
                | '(' tOBJECTS expression ')'             { $$ = new p6::stack_alloc_node(LINE, $3); }
                | '(' '?' lvalue ')'                      { $$ = new p6::address_of_node(LINE, $3); }
                /* FUNCTIONS */
                | function		          { $$ = $1; }
                ;

lval : tID             { $$ = new cdk::variable_node(LINE, $1); }
     ;

opt_exprs: /* empty */        { $$ = EMPTY; }
         | exprs              { $$ = $1; }

exprs: expr                   { $$ = new cdk::sequence_node(LINE, $1); }
     | exprs ',' expr         { $$ = new cdk::sequence_node(LINE, $2, $1); }

%%
