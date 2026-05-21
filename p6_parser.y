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

  cdk::takum3_type::value_type      *t;          /* takum3 value  */
  cdk::balanced3_type::value_type   *b;          /* balanced3 value */
  std::string                       *s;          /* symbol name or string literal */
  cdk::basic_node                   *node;       /* node pointer */
  cdk::sequence_node                *sequence;
  cdk::expression_node              *expression; /* expression nodes */
  cdk::lvalue_node                  *lvalue;
  p6::block_node                    *block; /* block nodes */
  std::vector<std::shared_ptr<cdk::basic_type>> *types;
  std::shared_ptr<cdk::functional_type> ftype;
};

%token <b> tBALANCED
%token <t> tTAKUM
%token <s> tID tSTRING
%token tTYPE_VOID tTYPE_STRING tTYPE_REAL tTYPE_INT tTYPE_POINTER
%token tPUBLIC tPRIVATE
%token tRETURN tEXTERN tFORWARD tTYPE_AUTO
%token tIF tELSE tELIF
%token tWHILE tSTOP tNEXT
%token tPRINT tPRINTLN tREAD
%token tBEGIN tEND
%token tSIZEOF tNULL
%token tARROW

%nonassoc tELSE

%right '='
%left tGE tLE tEQ tNE '>' '<' tAND tOR
%left '+' '-'
%left '*' '/' '%'
%nonassoc tUNARY
%left tPRINT tPRINTLN

%type <node> program instr
%type <sequence> instrs opt_instrs 
%type <expression> expr
%type <lvalue> lvalue
%type <sequence> decls
%type <node> decl vardec fundecl fundef arrow_fundef elif
%type <type> data_type void_type
%type <expression> opt_initializer
%type <sequence> vardecs argdecs exprs opt_exprs opt_decls opt_vardecs
%type <node> argdec return
%type <block> block
%type <types> data_types
%type <ftype> func_type

%{
//-- The rules below will be included in yyparse, the main parsing function.
%}
%%

program :  opt_decls tBEGIN opt_vardecs opt_instrs tEND { 
                                   auto main_program = new p6::program_node(LINE, new p6::block_node(LINE, $3, $4));
                                   compiler->ast(new cdk::sequence_node(LINE, main_program, $1)); 
                              }
        ;

block   : '{' opt_vardecs opt_instrs '}' { $$ = new p6::block_node(LINE, $2, $3); }
        ;

decls :      decl { $$ = new cdk::sequence_node(LINE, $1); }
     | decls decl { $$ = new cdk::sequence_node(LINE, $2, $1); }
     ;

opt_decls : decls         { $$ = $1; }
          | /* empty */   { $$ = EMPTY; }
          ;

opt_instrs: instrs      { $$ = $1; } 
          | /* empty */ { $$ = EMPTY; }
          ;

decl  :        vardecs    { $$ = $1; }
             | fundecl    { $$ = $1; }
             | fundef     { $$ = $1; }
             | arrow_fundef { $$ = $1; }
             ;

vardec       : tPUBLIC  data_type tID  opt_initializer { 
                    $$ = new p6::variable_declaration_node(LINE, tPUBLIC, $2, *$3, $4); 
               }
             | tFORWARD data_type tID                       { 
                    $$ = new p6::variable_declaration_node(LINE, tFORWARD, $2, *$3, nullptr); 
               }
             | data_type tID  opt_initializer              { 
                    $$ = new p6::variable_declaration_node(LINE, tPRIVATE, $1, *$2, $3); 
               }
             | tPUBLIC tID opt_initializer                 {
                    $$ = new p6::variable_declaration_node(LINE, tPUBLIC, cdk::primitive_type::create(0, cdk::TYPE_UNSPEC), *$2, $3);
             }
             | tPUBLIC tTYPE_AUTO tID '=' expr {
                    $$ = new p6::variable_declaration_node(LINE, tPUBLIC, cdk::primitive_type::create(0, cdk::TYPE_UNSPEC),  *$3, $5);
             }
             | tTYPE_AUTO tID '=' expr {
               $$ = new p6::variable_declaration_node(LINE, tPRIVATE, cdk::primitive_type::create(0, cdk::TYPE_UNSPEC),  *$2, $4);
             }
             ;

vardecs      : vardec ';'         { $$ = new cdk::sequence_node(LINE, $1);     }
             | vardecs vardec ';' { $$ = new cdk::sequence_node(LINE, $2, $1); }
             ;

opt_vardecs : vardecs         { $$ = $1; }
            | /* empty */     { $$ = EMPTY; }
            ;
             
data_type    : tTYPE_STRING                     { $$ = cdk::primitive_type::create(4, cdk::TYPE_STRING);  }
             | tTYPE_INT                        { $$ = cdk::primitive_type::create(4, cdk::TYPE_INT);     }
             | tTYPE_REAL                       { $$ = cdk::primitive_type::create(8, cdk::TYPE_DOUBLE);  }
             | tTYPE_POINTER '[' data_type ']'  { $$ = cdk::reference_type::create(4, $3); };
             ;

opt_initializer  : /* empty */         { $$ = nullptr; /* must be nullptr, not NIL */ }
                 | '=' expr     { $$ = $2; }
                 ;
       
void_type   : tTYPE_VOID { $$ = cdk::primitive_type::create(0, cdk::TYPE_VOID); }
            ;

func_type   : data_type '<' '>' { $$ = cdk::functional_type::create($1); }
            | data_type '<' data_types '>' { $$ = cdk::functional_type::create(*$3, $1); delete $3; }
            ;

data_types  : data_type { $$ = new std::vector<std::shared_ptr<cdk::basic_type>>(); $$->push_back($1); }
            | data_types ',' data_type { $$ = $1; $$->push_back($3); }
            ;
             
fundecl  :          func_type  tID '<' argdecs '>' { $$ = new p6::function_declaration_node(LINE, tPRIVATE, *$2, $1); }
         | tPUBLIC  func_type  tID '<' argdecs '>' { $$ = new p6::function_declaration_node(LINE, tPUBLIC,  *$3, $2); }
         |          tTYPE_AUTO tID '<' argdecs '>' { $$ = new p6::function_declaration_node(LINE, tPRIVATE, *$2, nullptr); }
         | tPUBLIC  tTYPE_AUTO tID '<' argdecs '>' { $$ = new p6::function_declaration_node(LINE, tPUBLIC, *$3, nullptr); }
         |          void_type  tID '<' argdecs '>' { $$ = new p6::function_declaration_node(LINE, tPRIVATE, *$2, cdk::functional_type::create($1)); }
         | tPUBLIC  void_type  tID '<' argdecs '>' { $$ = new p6::function_declaration_node(LINE, tPUBLIC, *$3, cdk::functional_type::create($2)); }
         ;

fundef   :         func_type  tID '<' argdecs '>' block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $1, *$2, $4, $6); }
         | tPUBLIC func_type  tID '<' argdecs '>' block { $$ = new p6::function_definition_node(LINE, tPUBLIC,  $2, *$3, $5, $7); }
         |         tTYPE_AUTO tID '<' argdecs '>' block { $$ = new p6::function_definition_node(LINE, tPRIVATE, nullptr, *$2, $4, $6); }
         | tPUBLIC tTYPE_AUTO tID '<' argdecs '>' block { $$ = new p6::function_definition_node(LINE, tPUBLIC,  nullptr, *$3, $5, $7); }
         |         void_type  tID '<' argdecs '>' block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $1, *$2, $4, $6); }
         | tPUBLIC void_type  tID '<' argdecs '>' block { $$ = new p6::function_definition_node(LINE, tPUBLIC,  $2, *$3, $5, $7); }
         ;

arrow_fundef :         tID '(' ')'         tARROW void_type block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $5, *$1, new cdk::sequence_node(LINE), $6); }
             | tPUBLIC tID '(' ')'         tARROW void_type block { $$ = new p6::function_definition_node(LINE, tPUBLIC, $6, *$2, new cdk::sequence_node(LINE), $7); }
             |         tID '(' ')'         tARROW data_type block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $5, *$1, new cdk::sequence_node(LINE), $6); }
             | tPUBLIC tID '(' ')'         tARROW data_type block { $$ = new p6::function_definition_node(LINE, tPUBLIC, $6, *$2, new cdk::sequence_node(LINE), $7); }
             |         tID '(' argdecs ')' tARROW void_type block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $6, *$1, $3, $7); }
             | tPUBLIC tID '(' argdecs ')' tARROW void_type block { $$ = new p6::function_definition_node(LINE, tPUBLIC, $7, *$2, $4, $8); }
             |         tID '(' argdecs ')' tARROW data_type block { $$ = new p6::function_definition_node(LINE, tPRIVATE, $6, *$1, $3, $7); }
             | tPUBLIC tID '(' argdecs ')' tARROW data_type block { $$ = new p6::function_definition_node(LINE, tPUBLIC, $7, *$2, $4, $8); }
             |         tID '(' ')'         tARROW tTYPE_AUTO block { $$ = new p6::function_definition_node(LINE, tPRIVATE, nullptr, *$1, new cdk::sequence_node(LINE), $6); }
             | tPUBLIC tID '(' ')'         tARROW tTYPE_AUTO block { $$ = new p6::function_definition_node(LINE, tPUBLIC, nullptr, *$2, new cdk::sequence_node(LINE), $7); }
             |         tID '(' argdecs ')' tARROW tTYPE_AUTO block { $$ = new p6::function_definition_node(LINE, tPRIVATE, nullptr, *$1, $3, $7); }
             | tPUBLIC tID '(' argdecs ')' tARROW tTYPE_AUTO block { $$ = new p6::function_definition_node(LINE, tPUBLIC, nullptr, *$2, $4, $8); }
             ;

argdecs  : /* empty */         { $$ = new cdk::sequence_node(LINE);  }
         |             argdec  { $$ = new cdk::sequence_node(LINE, $1);     }
         | argdecs ',' argdec  { $$ = new cdk::sequence_node(LINE, $3, $1); }
         ;

argdec   : data_type tID { $$ = new p6::variable_declaration_node(LINE, tPRIVATE, $1, *$2, nullptr); }
         ;

return   : tRETURN             ';' { $$ = new p6::return_node(LINE, nullptr); }
         | tRETURN expr ';' { $$ = new p6::return_node(LINE, $2); }
         ;

instrs: instr        { $$ = new cdk::sequence_node(LINE, $1); }
      | instrs instr { $$ = new cdk::sequence_node(LINE, $2, $1); }

instr:
     expr ';'                         { $$ = new p6::evaluation_node(LINE, $1); }

     /* PRINTING */
     | expr tPRINT                      { $$ = new p6::print_node(LINE, new cdk::sequence_node(LINE, $1), false); }
     | expr tPRINTLN                    { $$ = new p6::print_node(LINE, new cdk::sequence_node(LINE, $1), true); }
     
     /* CYCLES */
     | tWHILE '(' expr ')' block        { $$ = new p6::while_node(LINE, $3, $5); }
     | tNEXT ';'                         { $$ = new p6::next_node(LINE); }
     | tNEXT tBALANCED ';'               { $$ = new p6::next_node(LINE, $2->to_int()); }
     | tSTOP ';'                         { $$ = new p6::stop_node(LINE);  }
     | tSTOP tBALANCED ';'               { $$ = new p6::stop_node(LINE, $2->to_int());  }

     | return     { $$ = $1; }

     /* CONDITIONS */
     | tIF '(' expr ')' block          { $$ = new p6::if_node(LINE, $3, $5); }
     | tIF '(' expr ')' block elif     { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
     | tIF '(' expr ')' instr          { $$ = new p6::if_node(LINE, $3, new p6::block_node(LINE, EMPTY, new cdk::sequence_node(LINE, $5))); }
     | tIF '(' expr ')' instr elif     { $$ = new p6::if_else_node(LINE, $3, new p6::block_node(LINE, EMPTY, new cdk::sequence_node(LINE, $5)), $6); }
     ;

elif : tELIF '(' expr ')' block  elif  { $$ = new p6::if_else_node(LINE, $3, $5, $6); } 
     | tELIF '(' expr ')' instr  elif  { $$ = new p6::if_else_node(LINE, $3, new p6::block_node(LINE, EMPTY, new cdk::sequence_node(LINE, $5)), $6); } 
     | tELIF '(' expr ')' block        { $$ = new p6::if_node(LINE, $3, $5); }
     | tELIF '(' expr ')' instr        { $$ = new p6::if_node(LINE, $3, new p6::block_node(LINE, EMPTY, new cdk::sequence_node(LINE, $5))); }
     | tELSE              block        { $$ = $2; }
     | tELSE              instr        { $$ = new p6::block_node(LINE, EMPTY, new cdk::sequence_node(LINE, $2)); }
     ;

expr : 
     /* EXPRESSION DELIMITERS */
      '(' expr ')'           { $$ = $2; }
     
     /* NUMBERS AND STRINGS */
     | tBALANCED             { $$ = new cdk::balanced3_node(LINE, *$1); delete $1; }
     | tTAKUM                { $$ = new cdk::takum3_node(LINE, *$1); delete $1; }
     | tSTRING               { $$ = new cdk::string_node(LINE, *$1); delete $1; }
     | tNULL                 { $$ = new p6::null_node(LINE); }
     
     /* UNARY EXPRESSIONS */
     | '-' expr %prec tUNARY { $$ = new cdk::unary_minus_node(LINE, $2); } // TODO:check
     | '+' expr %prec tUNARY { $$ = new cdk::unary_plus_node(LINE, $2); }
     | '~' expr              { $$ = new cdk::not_node(LINE, $2); }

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

     /* MORE LOGICAL EXPRESSIONS */
     | expr tAND expr        { $$ = new cdk::and_node(LINE, $1, $3); }
     | expr tOR expr         { $$ = new cdk::or_node (LINE, $1, $3); }

     /* LEFT VALUES */
     | lvalue                { $$ = new cdk::rvalue_node(LINE, $1); }
     
     /* ASSIGNMENTS */
     | lvalue '=' expr       { $$ = new cdk::assignment_node(LINE, $1, $3); }
     
     /* INPUT */
     | tREAD                 { $$ = new p6::read_node(LINE); }

     /* SIZE */
     | tSIZEOF '(' expr ')'  { $$ = new p6::sizeof_node(LINE, $3); }

     /* FUNCTION CALLS */
     | tID '(' opt_exprs ')' { $$ = new p6::function_call_node(LINE, *$1, $3); }

     /* MEMORY ALLOCATIONS */
     | '[' expr ']'          { $$ = new p6::stack_alloc_node(LINE, $2); }

     /* ADDRESSES */
     | lvalue '?'            { $$ = new p6::address_of_node(LINE, $1); }
     ;

lvalue : tID                 { $$ = new cdk::variable_node(LINE, $1); }
     ;

opt_exprs: /* empty */       { $$ = EMPTY; }
         | exprs             { $$ = $1; }
         ;

exprs: expr                  { $$ = new cdk::sequence_node(LINE, $1); }
     | exprs ',' expr        { $$ = new cdk::sequence_node(LINE, $3, $1); }
     ;

%%
