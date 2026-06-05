#include <string>
#include <sstream>
#include "targets/type_checker.h"
#include "targets/postfix_writer.h"
#include "targets/frame_size_calculator.h"
#include ".auto/all_nodes.h"  // all_nodes.h is automatically generated
#include "targets/fix_function_name.h"

static std::shared_ptr<cdk::basic_type> function_return_type(std::shared_ptr<p6::symbol> f) {
  auto t = f->type();
  if (t->name() == cdk::TYPE_FUNCTIONAL)
    return cdk::functional_type::cast(t)->output(0);
  return t;
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_nil_node(cdk::nil_node * const node, int lvl) {
  // EMPTY
}

void p6::postfix_writer::do_data_node(cdk::data_node * const node, int lvl) {
  // EMPTY
}

void p6::postfix_writer::do_double_node(cdk::double_node * const node, int lvl) {
  // EMPTY
}

void p6::postfix_writer::do_balanced3_node(cdk::balanced3_node * const node, int lvl) {
  _pf.BALANCED3(node->value()); // push a balanced3 literal
}

void p6::postfix_writer::do_posit3_node(cdk::posit3_node * const node, int lvl) {
  // EMPTY
}

void p6::postfix_writer::do_takum3_node(cdk::takum3_node * const node, int lvl) {
  _pf.TAKUM3(node->value()); // push a takum3 literal
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_sequence_node(cdk::sequence_node * const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++) {
    node->node(i)->accept(this, lvl);
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_integer_node(cdk::integer_node * const node, int lvl) {
  // EMPTY
}

void p6::postfix_writer::do_string_node(cdk::string_node * const node, int lvl) {
  int lbl1;

  /* generate the string */
  _pf.RODATA(); // strings are DATA readonly
  _pf.ALIGN(); // make sure we are aligned
  _pf.LABEL(mklbl(lbl1 = ++_lbl)); // give the string a name
  _pf.SSTRING(node->value()); // output string characters

  if (inFunction()) {
    /* leave the address on the stack */
    _pf.TEXT(); // return to the TEXT segment
    _pf.ADDR(mklbl(lbl1)); // the string to be stored
  } else {
    _pf.DATA(); // return to the DATA segment
    _pf.SADDR(mklbl(lbl1)); // the string to be stored
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_unary_minus_node(cdk::unary_minus_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->argument()->accept(this, lvl); // determine the value

  if (node->is_typed(cdk::TYPE_BALANCED3))
    _pf.BNEG();
  else if (node->is_typed(cdk::TYPE_TAKUM3))
    _pf.TNEG();
}

void p6::postfix_writer::do_unary_plus_node(cdk::unary_plus_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl); // determine the value
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_add_node(cdk::add_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->left()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  } else if (node->is_typed(cdk::TYPE_POINTER) && node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2I();
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  } else if (node->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2I();
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TADD();
  } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.BADD();
  } else if (node->is_typed(cdk::TYPE_POINTER)) {
    _pf.ADD();
  } else {
    error(node->lineno(), "unsupported type for addition");
  }
}

void p6::postfix_writer::do_sub_node(cdk::sub_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->left()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  } else if (node->is_typed(cdk::TYPE_POINTER) && node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2I();
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  } else if (node->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2I();
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TSUB();
  } else if (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER)) {
    _pf.SUB(); // binary subtract of 32-bit addresses
  } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.BSUB();
  } else if (node->is_typed(cdk::TYPE_POINTER)) {
    _pf.SUB();
  } else {
    error(node->lineno(), "unsupported type for subtraction");
  }

  if (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER)) {
    // the difference between two pointers must be divided by the size of what they're referencing
    auto lref = cdk::reference_type::cast(node->left()->type());
    _pf.INT(std::max(static_cast<size_t>(1), lref->referenced()->size()));
    _pf.DIV();
    _pf.I2B(); // convert binary element count to balanced3
  }                               
}

void p6::postfix_writer::do_mul_node(cdk::mul_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_BALANCED3))   _pf.BMUL();
  else if (node->is_typed(cdk::TYPE_TAKUM3)) _pf.TMUL();
  else error(node->lineno(), "unsupported type in multiplication");                                
}

void p6::postfix_writer::do_div_node(cdk::div_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_BALANCED3))   _pf.BDIV();
  else if (node->is_typed(cdk::TYPE_TAKUM3)) _pf.TDIV();
  else error(node->lineno(), "unsupported type in division");                              
}

void p6::postfix_writer::do_mod_node(cdk::mod_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->right()->accept(this, lvl);
  _pf.DUP64(); // save right value for later
  node->left()->accept(this, lvl);
  _pf.SWAP64();
  _pf.BMOD(); 

  int elseblock = ++_lbl;
  int ifend = ++_lbl;

  _pf.DUP64();
  _pf.B2I();
  _pf.INT(0);
  _pf.JGE(mklbl(elseblock));

  // add right value if result is less than 0
  _pf.SWAP64();
  _pf.BADD();
  _pf.JMP(mklbl(ifend));

  // trash right value if it is not
  _pf.LABEL(mklbl(elseblock));
  _pf.SWAP64();
  _pf.TRASH(8);

  _pf.LABEL(mklbl(ifend));
}


// Helper: emit a comparison via an RTS call.  All families return balanced3_t
// by value (eax:edx).  balanced3_XX takes two 8-byte args;
// takum3_XX takes two 16-byte args. Operands are pushed right-to-left (cdecl).
static void emit_cmp(cdk::binary_operation_node *const node,
                     const std::string &op,
                     basic_ast_visitor *self,
                     cdk::basic_postfix_emitter &pf, int lvl) {
  std::string prefix;
  int arg_size = 0;

  if (node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    prefix = "balanced3_";
    arg_size = 8;
  } else if (node->left()->is_typed(cdk::TYPE_TAKUM3)) {
    prefix = "takum3_";
    arg_size = 16;
  } else if (node->left()->is_typed(cdk::TYPE_POINTER)) {
    node->right()->accept(self, lvl + 2);
    node->left()->accept(self, lvl + 2);
    pf.SUB();
    pf.I2B();
    if (op == "ne") pf.KNOT();
    return;
  } else {
    throw std::string("unsupported type in comparison");
  }

  node->right()->accept(self, lvl + 2);
  node->left()->accept(self, lvl + 2);

  pf.CALL(prefix + op);
  pf.TRASH(arg_size * 2);

  // comparison result should be balanced3 truth: -1, 0, +1
  pf.LDFVAL64I();
}

void p6::postfix_writer::do_lt_node(cdk::lt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  emit_cmp(node, "lt", this, _pf, lvl);
}

void p6::postfix_writer::do_le_node(cdk::le_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  emit_cmp(node, "le", this, _pf, lvl);
}

void p6::postfix_writer::do_ge_node(cdk::ge_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  emit_cmp(node, "ge", this, _pf, lvl);
}

void p6::postfix_writer::do_gt_node(cdk::gt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  emit_cmp(node, "gt", this, _pf, lvl);
}

void p6::postfix_writer::do_ne_node(cdk::ne_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  emit_cmp(node, "ne", this, _pf, lvl);
}

void p6::postfix_writer::do_eq_node(cdk::eq_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  emit_cmp(node, "eq", this, _pf, lvl);
}

void p6::postfix_writer::do_not_node(cdk::not_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  
  node->argument()->accept(this, lvl);
  _pf.KNOT();
}

void p6::postfix_writer::do_and_node(cdk::and_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  int lbl_end = ++_lbl;

  node->left()->accept(this, lvl);

  _pf.DUP64();
  _pf.B2I();
  _pf.INT(0);
  _pf.JLT(mklbl(lbl_end)); // false, skip right

  node->right()->accept(this, lvl);
  _pf.KAND();
  
  _pf.LABEL(mklbl(lbl_end));
}

void p6::postfix_writer::do_or_node(cdk::or_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  int lbl_end = ++_lbl;

  node->left()->accept(this, lvl);

  _pf.DUP64();
  _pf.B2I();
  _pf.INT(0);
  _pf.JGT(mklbl(lbl_end)); // true, skip right

  node->right()->accept(this, lvl);
  _pf.KOR();
  
  _pf.LABEL(mklbl(lbl_end));
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_rvalue_node(cdk::rvalue_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->lvalue()->accept(this, lvl);

  if (node->is_typed(cdk::TYPE_BALANCED3))
    _pf.LDBALANCED3();
  else if (node->is_typed(cdk::TYPE_TAKUM3))
    _pf.LDTAKUM3();
  else if (node->is_typed(cdk::TYPE_STRING) || node->is_typed(cdk::TYPE_POINTER))
    _pf.LDINT();
  else
    error(node->lineno(), "unsupported rvalue type");
}

void p6::postfix_writer::do_assignment_node(cdk::assignment_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->rvalue()->accept(this, lvl);

  if (node->is_typed(cdk::TYPE_TAKUM3) && node->rvalue()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  }

  if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.DUP128();
  } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.DUP64();
  } else {
    _pf.DUP32(); // pointer/string/int address-sized values
  }

  node->lvalue()->accept(this, lvl);

  if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.STTAKUM3();
  } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.STBALANCED3();
  } else if (node->is_typed(cdk::TYPE_POINTER) ||
             node->is_typed(cdk::TYPE_STRING)) {
    _pf.STINT();
  } else {
    error(node->lineno(), "unsupported assignment type");
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_program_node(p6::program_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  auto oldFunction = _function;
  auto oldFunctionName = _currentFunctionName;

  _function = p6::make_symbol(false, tPUBLIC, node->type(), "_main", false, true);
  _currentFunctionName = _function->name();

  _currentBodyRetLabel = mklbl(++_lbl);

  // generate the main function (RTS mandates that its name be "_main")
  frame_size_calculator lsc(_compiler, _symtab, _function);
  node->accept(&lsc, lvl);

  _pf.TEXT();
  _pf.ALIGN();
  _pf.GLOBAL("_main", _pf.FUNC());
  _pf.LABEL("_main");
  _pf.ENTER(lsc.localsize());

  auto oldInFunction = _inFunction;
  auto oldInFunctionBody = _inFunctionBody;

  _inFunction = true;
  _inFunctionBody = true;

  _offset = 0;
  _functionLabels.push("_main");
  node->block()->accept(this, lvl);
  _functionLabels.pop();

  // fall-through: no explicit return → default exit code 0
  _inFunctionBody = oldInFunctionBody;
  _inFunction = oldInFunction;

  // end the main function
  _pf.INT(0);
  _pf.STFVAL32I();

  _pf.LABEL(_currentBodyRetLabel);
  _pf.LEAVE();
  _pf.RET();

  _currentFunctionName = oldFunctionName;
  _function = oldFunction;

  // these are just a few library function imports
  _pf.EXTERN("readi");
  _pf.EXTERN("printi");
  _pf.EXTERN("print");
  _pf.EXTERN("prints");
  _pf.EXTERN("println");

  _pf.EXTERN("balanced3_read");
  _pf.EXTERN("balanced3_print");
  _pf.EXTERN("balanced3_lt");
  _pf.EXTERN("balanced3_le");
  _pf.EXTERN("balanced3_ge");
  _pf.EXTERN("balanced3_gt");
  _pf.EXTERN("balanced3_eq");
  _pf.EXTERN("balanced3_ne");
  _pf.EXTERN("takum3_read");
  _pf.EXTERN("takum3_print");
  _pf.EXTERN("takum3_lt");
  _pf.EXTERN("takum3_le");
  _pf.EXTERN("takum3_ge");
  _pf.EXTERN("takum3_gt");
  _pf.EXTERN("takum3_eq");
  _pf.EXTERN("takum3_ne");
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_evaluation_node(p6::evaluation_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl);
  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.TRASH(8);
  } else if (node->argument()->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TRASH(16);
  } else if (node->argument()->is_typed(cdk::TYPE_STRING)) {
    _pf.TRASH(4);
  } else if (node->argument()->is_typed(cdk::TYPE_POINTER)) {
    _pf.TRASH(4);
  } else {
    error(node->lineno(), "unsupported type for evaluation");
  }
}

void p6::postfix_writer::do_print_node(p6::print_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  for (size_t ix = 0; ix < node->arguments()->size(); ix++) {
    auto expr = dynamic_cast<cdk::expression_node*>(node->arguments()->node(ix));

    expr->accept(this, lvl);

    if (expr->is_typed(cdk::TYPE_BALANCED3)) {
      _externalFunctionsToDeclare.insert("balanced3_print");
      _pf.CALL("balanced3_print");
      _pf.TRASH(8);
    } else if (expr->is_typed(cdk::TYPE_TAKUM3)) {
      _externalFunctionsToDeclare.insert("takum3_print");
      _pf.CALL("takum3_print");
      _pf.TRASH(16);
    } else if (expr->is_typed(cdk::TYPE_STRING)) {
      _externalFunctionsToDeclare.insert("prints");
      _pf.CALL("prints");
      _pf.TRASH(4);
    } else {
      error(node->lineno(), "unsupported type for print");
    }
  }

  if (node->newline()) {
    _externalFunctionsToDeclare.insert("println");
    _pf.CALL("println");
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_read_node(p6::read_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _externalFunctionsToDeclare.insert("balanced3_read");
    _pf.CALL("balanced3_read");
    _pf.LDFVAL64I();  // balanced3 is returned in registers (eax:edx)
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _externalFunctionsToDeclare.insert("takum3_read");
    _pf.INT(16);
    _pf.ALLOC();   // allocate 16-byte result buffer; SP now points to it
    _pf.SP();      // push buffer address as the argument to takum3_read
    _pf.CALL("takum3_read");  // writes takum3 into the buffer
    _pf.TRASH(4);  // remove the pointer argument; 16-byte result is now at stack top
  } 
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_while_node(p6::while_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  
  int lbl1, lbl2;
  _pf.LABEL(mklbl(lbl1 = ++_lbl));
  node->condition()->accept(this, lvl);
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(lbl2 = ++_lbl));
  _cycleInit.push_back(lbl1);
  _cycleEnd.push_back(lbl2);
  node->block()->accept(this, lvl + 2);
  _cycleEnd.pop_back();
  _cycleInit.pop_back();
  _pf.JMP(mklbl(lbl1));
  _pf.LABEL(mklbl(lbl2));
}

void p6::postfix_writer::do_stop_node(p6::stop_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (_cycleEnd.size() >= node->level()) {
    size_t ix = _cycleEnd.size() - node->level();
    _pf.JMP(mklbl(_cycleEnd[ix]));
    _visitedFinalInstruction = true;
  } else {
    error(node->lineno(), "'stop' outside 'while'");
  }
}

void p6::postfix_writer::do_next_node(p6::next_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (_cycleInit.size() >= node->level()) {
    size_t ix = _cycleInit.size() - node->level();
    _pf.JMP(mklbl(_cycleInit[ix]));
    _visitedFinalInstruction = true;
  } else {
    error(node->lineno(), "'next' outside 'while'");
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_if_node(p6::if_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  
  int lbl1;
  node->condition()->accept(this, lvl);
  // Kleene: skip the then-branch when condition is not true (false or maybe, i.e., ≤ 0)
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(lbl1 = ++_lbl));
  node->block()->accept(this, lvl + 2);
  _pf.LABEL(mklbl(lbl1));
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_if_else_node(p6::if_else_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  int lbl1, lbl2;
  node->condition()->accept(this, lvl);
  // Kleene: jump to else when condition is not true (false or maybe, i.e., ≤ 0)
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(lbl1 = ++_lbl));
  node->thenblock()->accept(this, lvl + 2);
  _pf.JMP(mklbl(lbl2 = ++_lbl));
  _pf.LABEL(mklbl(lbl1));
  node->elseblock()->accept(this, lvl + 2);
  _pf.LABEL(mklbl(lbl1 = lbl2));
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_function_definition_node(p6::function_definition_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  
  if (_inFunctionBody) {
    error(node->lineno(), "cannot define function in body");
    return;
  }

  // remember symbol so that args and body know
  std::string id = fix_function_name(node->identifier());

  // if forward-declared, remove from extern declarations now that it's defined
  _functions_to_declare.erase(id);

  auto oldFunction = _function;
  auto oldFunctionName = _currentFunctionName;

  auto oldInFunction = _inFunction;
  auto oldInFunctionBody = _inFunctionBody;
  auto oldInFunctionArgs = _inFunctionArgs;

  _inFunction = true;

  _function = _symtab.find(id);

  if (_function == nullptr) {
    error(node->lineno(), "missing function symbol '" + id + "'");
    return;
  }

  _currentFunctionName = _function->name();
  _currentBodyRetLabel = mklbl(++_lbl);

  auto rettype = function_return_type(_function);

  _offset = 8;
  if (rettype->name() == cdk::TYPE_TAKUM3) {
    _offset += 4;
  }
  
  _symtab.push(); // scope of args

  _inFunctionArgs = true;

  for (size_t ix = 0; ix < node->arguments()->size(); ix++) {
    cdk::basic_node *arg = node->arguments()->node(ix);
    if (arg == nullptr) break; // this means an empty sequence of arguments
    arg->accept(this, 0); // the function symbol is at the top of the stack
  }

  _inFunctionArgs = false;

  _pf.TEXT();
  _pf.ALIGN();
  if (node->qualifier() == tPUBLIC) _pf.GLOBAL(_function->name(), _pf.FUNC());
  _pf.LABEL(_function->name());

  // compute stack size to be reserved for local variables
  frame_size_calculator lsc(_compiler, _symtab, _function);
  node->accept(&lsc, lvl);
  _pf.ENTER(lsc.localsize()); // total stack size reserved for local variables

  _offset = 0; // prepare for local variable

  // the following flag is a slight hack: it won't work with nested functions
  _inFunctionBody = true;
  os() << "        ;; before body " << std::endl;
  _functionLabels.push(_function->name());
  node->block()->accept(this, lvl + 4); // block has its own scope
  _functionLabels.pop();
  os() << "        ;; after body " << std::endl;
  _inFunctionBody = false;

  _pf.LABEL(_currentBodyRetLabel);
  _pf.LEAVE();
  _pf.RET();

  _symtab.pop(); // scope of arguments

  _currentFunctionName = oldFunctionName;
  _function = oldFunction;

  _inFunction = oldInFunction;
  _inFunctionBody = oldInFunctionBody;
  _inFunctionArgs = oldInFunctionArgs;

  if (node->identifier() == "p6") {
    // declare external functions
    for (std::string s : _functions_to_declare)
      _pf.EXTERN(s);
  }
}

void p6::postfix_writer::do_function_declaration_node(p6::function_declaration_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (_inFunctionBody) {
    error(node->lineno(), "cannot declare function in body");
    return;
  }

  auto function = new_symbol();
  
  if (!function) return;

  _functions_to_declare.insert(function->name());
  reset_new_symbol();
}

void p6::postfix_writer::do_function_call_node(p6::function_call_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  const std::string &id = node->identifier();

  auto symbol = _symtab.find(id);
  if (symbol == nullptr)
    error(node->lineno(), "symbol '" + id + "' is undeclared.");
  if (!symbol->isFunction())
    error(node->lineno(), "symbol '" + id + "' is not a function.");

  // extern functions use C calling convention: no hidden buffer for real returns
  bool returns_wide = node->is_typed(cdk::TYPE_TAKUM3) && symbol->qualifier() != tEXTERN;
  size_t args_size = 0;

  // Reserve hidden return buffer for native takum3 return values
  if (returns_wide) {
    _pf.INT(node->type()->size());
    _pf.ALLOC();
    _pf.SP(); // leave buffer address on stack
  }

  // Push arguments right-to-left
  for (int ax = node->arguments()->size() - 1; ax >= 0; --ax) {
    auto arg = dynamic_cast<cdk::expression_node*>(node->arguments()->node(ax));

    arg->accept(this, lvl + 2);

    if (symbol->argument_is_typed(ax, cdk::TYPE_TAKUM3) && arg->is_typed(cdk::TYPE_BALANCED3)) {
      _pf.B2T();
    }

    // compatibility with C language arguments
    if (symbol->qualifier() == tEXTERN) {
      if (symbol->argument_is_typed(ax, cdk::TYPE_TAKUM3)) {
        _pf.T2D();
        args_size += 8; // C double
      } else if (symbol->argument_is_typed(ax, cdk::TYPE_BALANCED3)) {
        _pf.B2I();
        args_size += 4; // C int
      } else {
        args_size += symbol->argument_type(ax)->size();
      }
    } else {
      args_size += symbol->argument_type(ax)->size();
    }
  }

  // For native takum3 returns, pass the hidden return-buffer pointer as an extra argument
  if (returns_wide) {
    _pf.SP();
    _pf.INT(args_size);
    _pf.ADD();
    _pf.LDINT();
  }

  _pf.CALL(id);

  // Remove explicit arguments
  if (args_size > 0)
    _pf.TRASH(args_size);

  if (returns_wide) {
    // Remove hidden return-buffer pointer argument
    _pf.TRASH(4);

    // Load the returned takum3 value from the hidden buffer
    _pf.LDTAKUM3();

    // Compact stack: move returned value into the original hidden-buffer slot
    _pf.SP();
    _pf.INT(node->type()->size());
    _pf.ADD();
    _pf.STTAKUM3();
  } else if (node->is_typed(cdk::TYPE_VOID)) {
    // No return value
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    // extern real: convert to takum3
    // in this case there is no need to pre-allocate space in the stack
    _pf.LDFVAL64F();
    _pf.D2T();
  } else if (node->is_typed(cdk::TYPE_BALANCED3) && symbol->qualifier() == tEXTERN) {
    // extern int: convert to balanced3
    _pf.LDFVAL32I();
    _pf.I2B();
  } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.LDFVAL64I();
  } else if (node->is_typed(cdk::TYPE_POINTER) ||
             node->is_typed(cdk::TYPE_STRING)) {
    _pf.LDFVAL32I();
  } else {
    error(node->lineno(), "forbidden function return type");
  }
}

void p6::postfix_writer::do_return_node(p6::return_node *const node, int lvl) {
  // _main's exit code is always a 32-bit integer; skip the functional-type check
  if (_currentFunctionName == "_main") {
    if (node->expression()) {
      node->expression()->accept(this, lvl + 2);
      _pf.B2I();  // exit code is always int; type checker may not have set balanced3 type
      _pf.STFVAL32I();
    }
    _pf.JMP(_currentBodyRetLabel);
    _visitedFinalInstruction = true;
    return;
  }

  try {
    p6::type_checker checker(_compiler, _symtab, this);
    checker.set_function(_function);
    node->accept(&checker, 0);
  } catch (const std::string &problem) {
    std::cerr << node->lineno() << ": " << problem << std::endl;
    return;
  }

  auto rettype = function_return_type(_function);
  auto rname = rettype->name();

  if (rname == cdk::TYPE_VOID) {
    // nothing
  } else if (rname == cdk::TYPE_TAKUM3) {
    node->expression()->accept(this, lvl + 2);

    if (node->expression()->is_typed(cdk::TYPE_BALANCED3))
      _pf.B2T();

    _pf.LOCAL(8);   // address of hidden return ptr slot
    _pf.LDINT();    // hidden return ptr
    _pf.STTAKUM3();
  } else if (rname == cdk::TYPE_BALANCED3) {
    node->expression()->accept(this, lvl + 2);
    _pf.STFVAL64I();
  } else {
    node->expression()->accept(this, lvl + 2);
    if (node->expression()->is_typed(cdk::TYPE_BALANCED3))
      _pf.B2I();
    _pf.STFVAL32I();
  }

  _pf.JMP(_currentBodyRetLabel);
  _visitedFinalInstruction = true;
}

void p6::postfix_writer::do_block_node(p6::block_node * const node, int lvl) {
  _symtab.push(); // for block-local variables

  if (node->has_declarations())
    node->declarations()->accept(this, lvl + 2);

  if (node->has_instructions()) {
    _visitedFinalInstruction = false;
    for (size_t i = 0; i < node->instructions()->size(); i++) {
      auto child = node->instructions()->node(i);

      if (_visitedFinalInstruction) {
        error(node->lineno(), "unreachable code; further instructions found after a final instruction");
      }

      child->accept(this, lvl + 2);
    }
    _visitedFinalInstruction = false;
  }

  _symtab.pop();
}

void p6::postfix_writer::do_address_of_node(p6::address_of_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->lvalue()->accept(this, lvl + 2);
}

void p6::postfix_writer::do_stack_alloc_node(p6::stack_alloc_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  auto ref = cdk::reference_type::cast(node->type())->referenced();

  node->argument()->accept(this, lvl);

  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2I();
  }

  _pf.INT(std::max(static_cast<size_t>(1), ref->size()));
  _pf.MUL();
  _pf.ALLOC();
  _pf.SP();
}

void p6::postfix_writer::do_sizeof_node(p6::sizeof_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  auto size = static_cast<long long>(node->expression()->type()->size());

  cdk::balanced3_type::value_type value(size);
  _pf.BALANCED3(value);
}

void p6::postfix_writer::do_variable_node(cdk::variable_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  const std::string &id = node->name();
  auto symbol = _symtab.find(id);

  if (symbol == nullptr) {
    error(node->lineno(), "undeclared variable '" + id + "'");
    return;
  }

  if (symbol->global()) {
    _pf.ADDR(symbol->name());
  } else {
    _pf.LOCAL(symbol->offset());
  }
}

void p6::postfix_writer::do_variable_declaration_node(p6::variable_declaration_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  auto id = node->identifier();
  auto function = _function;

  // extern / forward
  if (node->qualifier() == tFORWARD || node->qualifier() == tEXTERN) {
    if (function == nullptr)
      _functions_to_declare.insert(id);
    else
      error(node->lineno(), ": trying to declare global in block");
    return;
  }

  // symbol offset
  int offset = 0;
  int typesize = node->type()->size();

  if (_inFunctionBody) {
    _offset -= typesize;
    offset = _offset;
  } else if (_inFunctionArgs) {
    offset = _offset;
    _offset += typesize;
  } else {
    offset = 0; // global
    _functions_to_declare.erase(id);
  }

  auto symbol = new_symbol();
  if (symbol) {
    symbol->offset(offset);
    reset_new_symbol();
  }

  // local variables
  if (_inFunctionBody) {
    if (!node->initializer())
      return;

    node->initializer()->accept(this, lvl);

    if (node->is_typed(cdk::TYPE_TAKUM3)) {
      if (node->initializer()->is_typed(cdk::TYPE_BALANCED3))
        _pf.B2T();

      _pf.LOCAL(symbol->offset());
      _pf.STTAKUM3();
    } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
      _pf.LOCAL(symbol->offset());
      _pf.STBALANCED3();
    } else if (node->is_typed(cdk::TYPE_POINTER) ||
               node->is_typed(cdk::TYPE_STRING) ||
               node->is_typed(cdk::TYPE_FUNCTIONAL)) {
      _pf.LOCAL(symbol->offset());
      _pf.STINT();
    } else {
      error(node->lineno(), ": cannot initialize '" + id + "'");
    }

    return;
  }

  // global variables
  if (function == nullptr) {
    if (node->initializer() == nullptr) {
      _pf.BSS();
      _pf.ALIGN();
      _pf.LABEL(id);
      _pf.SALLOC(typesize);
      return;
    }

    _pf.DATA();
    _pf.ALIGN();
    _pf.LABEL(id);

    // balanced3
    if (node->is_typed(cdk::TYPE_BALANCED3)) {
      auto b3ini = dynamic_cast<cdk::balanced3_node*>(node->initializer());

      if (b3ini) {
        _pf.SBALANCED3(b3ini->value());
      } else {
        error(node->lineno(), ": non-literal initializer for global balanced3 '" + id + "'");
      }

    // takum3
    } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
      auto b3ini =
          dynamic_cast<cdk::balanced3_node*>(node->initializer());

      auto t3ini =
          dynamic_cast<cdk::takum3_node*>(node->initializer());

      if (b3ini) {
        _pf.STAKUM3(cdk::takum3_type::value_type(b3ini->value()));
      } else if (t3ini) {
        _pf.STAKUM3(t3ini->value());
      } else {
        error(node->lineno(), ": non-literal initializer for global takum3 '" + id + "'");
      }

    // string
    } else if (node->is_typed(cdk::TYPE_STRING)) {
      auto strini = dynamic_cast<cdk::string_node*>(node->initializer());

      if (strini) {
        int lbl = ++_lbl;

        _pf.RODATA();
        _pf.ALIGN();
        _pf.LABEL(mklbl(lbl));
        _pf.SSTRING(strini->value());

        _pf.DATA();
        _pf.SADDR(mklbl(lbl));
      } else {
        error(node->lineno(), ": non-literal initializer for global string '" + id + "'");
      }

    // pointer/function
    } else if (node->is_typed(cdk::TYPE_POINTER) || node->is_typed(cdk::TYPE_FUNCTIONAL)) {
      if (dynamic_cast<p6::null_node*>(node->initializer())) {
        _pf.SINT(0);
      } else {
        error(node->lineno(), ": non-literal initializer for global pointer/function '" + id + "'");
      }
    } else {
      error(node->lineno(), ": unsupported global initializer for '" + id + "'");
    }

    return;
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_null_node(p6::null_node *const node, int lvl) {
  if (inFunction()) {
    _pf.INT(0);
  } else {
    _pf.SINT(0);
  }
}

void p6::postfix_writer::do_index_node(p6::index_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->base()->accept(this, lvl + 2);

  if (dynamic_cast<cdk::lvalue_node*>(node->base()) != nullptr) {
    _pf.LDINT();
  }

  node->index()->accept(this, lvl + 2);

  if (node->index()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2I();
  }

  auto base_type = node->base()->type();
  auto ref = cdk::reference_type::cast(base_type)->referenced();

  _pf.INT(std::max(static_cast<size_t>(1), ref->size()));
  _pf.MUL();
  _pf.ADD();
}
