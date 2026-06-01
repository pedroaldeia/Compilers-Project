#include <string>
#include <sstream>
#include "targets/type_checker.h"
#include "targets/postfix_writer.h"
#include "targets/frame_size_calculator.h"
#include ".auto/all_nodes.h"  // all_nodes.h is automatically generated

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
  _pf.INT(node->value()); // push an integer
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
    _pf.TEXT(_functionLabels.top()); // return to the TEXT segment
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
  // else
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
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  } else if (node->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TADD();
  } else {
    _pf.BADD();
  }
}

void p6::postfix_writer::do_sub_node(cdk::sub_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->left()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  } else if (node->is_typed(cdk::TYPE_POINTER) && node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_TAKUM3) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.B2T();
  } else if (node->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_BALANCED3)) {
    auto ref = cdk::reference_type::cast(node->type());
    _pf.INT(std::max(static_cast<size_t>(1), ref->referenced()->size()));
    _pf.MUL();
  }

  if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TSUB();
  } else {
    _pf.BSUB();
  }

  if (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER)) {
    // the difference between two pointers must be divided by the size of what they're referencing
    auto lref = cdk::reference_type::cast(node->left()->type());
    _pf.INT(std::max(static_cast<size_t>(1), lref->referenced()->size()));
    _pf.DIV();
  }                               
}

void p6::postfix_writer::do_mul_node(cdk::mul_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_BALANCED3))   _pf.BMUL();
  else if (node->is_typed(cdk::TYPE_TAKUM3)) _pf.TMUL();
  // else                                      
}

void p6::postfix_writer::do_div_node(cdk::div_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  if (node->is_typed(cdk::TYPE_BALANCED3))   _pf.BDIV();
  else if (node->is_typed(cdk::TYPE_TAKUM3)) _pf.TDIV();
  // else                                    
}

void p6::postfix_writer::do_mod_node(cdk::mod_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);

  _pf.BMOD();

  // balanced3_div rounds to nearest, but % must truncate toward zero.
  int lbl = ++_lbl;
  _pf.DUP64();
  _pf.B2I();
  _pf.INT(0);
  // if mod result less than 0 add right val again
  _pf.JGE(mklbl(lbl));
  node->right()->accept(this, lvl);
  _pf.BADD();
  _pf.LABEL(mklbl(lbl));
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

  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.KAND();
}

void p6::postfix_writer::do_or_node(cdk::or_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.KOR();
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_rvalue_node(cdk::rvalue_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->lvalue()->accept(this, lvl);

  if (node->is_typed(cdk::TYPE_BALANCED3))
    _pf.LDBALANCED3();
  else if (node->is_typed(cdk::TYPE_TAKUM3))
    _pf.LDTAKUM3();
  else
    error(node->lineno(), "unsupported rvalue type");
}

void p6::postfix_writer::do_assignment_node(cdk::assignment_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  bool wide = node->is_typed(cdk::TYPE_TAKUM3);

  node->rvalue()->accept(this, lvl);

  if (wide)
    _pf.DUP128();
  else
    _pf.DUP64();

  if (new_symbol() == nullptr) {
    node->lvalue()->accept(this, lvl);
  } else {
    _pf.DATA();
    _pf.ALIGN();
    _pf.LABEL(new_symbol()->name());
    reset_new_symbol();

    if (node->is_typed(cdk::TYPE_TAKUM3))
      _pf.STAKUM3(cdk::takum3_type::value_type(0));
    else if (node->is_typed(cdk::TYPE_BALANCED3))
      _pf.SBALANCED3(cdk::balanced3_type::value_type(0LL));

    _pf.TEXT();
    node->lvalue()->accept(this, lvl);
  }

  if (node->is_typed(cdk::TYPE_TAKUM3))
    _pf.STTAKUM3();
  else if (node->is_typed(cdk::TYPE_BALANCED3))
    _pf.STBALANCED3();
  else
    error(node->lineno(), "unsupported assignment type");
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_program_node(p6::program_node * const node, int lvl) {
  // Note that Simple doesn't have functions. Thus, it doesn't need
  // a function node. However, it must start in the main function.
  // The ProgramNode (representing the whole program) doubles as a
  // main function node.

  // TODO CHECK THIS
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

  _offset = 0;
  _functionLabels.push("_main");
  node->block()->accept(this, lvl);
  _functionLabels.pop();

  _pf.LABEL(_currentBodyRetLabel);

  // end the main function
  _pf.INT(0);
  _pf.STFVAL32I();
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

  // TODO: takum and balanced
  // _pf.EXTERN("");
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_evaluation_node(p6::evaluation_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl); // determine the value
  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.TRASH(8); // delete the evaluated balanced3 value
  } else if (node->argument()->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TRASH(16); // delete the evaluated 16-byte logarithmic real value
  } else if (node->argument()->is_typed(cdk::TYPE_STRING)) {
    _pf.TRASH(4); // delete the evaluated value's address
  } else {
    error(node->lineno(), "unsupported type for evaluation");
  }
}

void p6::postfix_writer::do_print_node(p6::print_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  for (size_t ix = 0; ix < node->arguments()->size(); ix++) {
    auto expr = dynamic_cast<cdk::expression_node*>(node->arguments()->node(ix));

    expr->accept(this, lvl); // expression to print
    if (expr->is_typed(cdk::TYPE_BALANCED3)) {
      _pf.CALL("balanced3_print");
      _pf.TRASH(8); // delete the printed balanced3 value
    } else if (expr->is_typed(cdk::TYPE_TAKUM3)) {
      _pf.CALL("takum3_print");
    } else if (expr->is_typed(cdk::TYPE_STRING)) {
      _externalFunctionsToDeclare.insert("prints");
      _pf.CALL("prints");
      _pf.TRASH(4); // delete the printed value's address
    } else error(node->lineno(), "unsupported type for print");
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
    _pf.LDBALANCED3();
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _externalFunctionsToDeclare.insert("takum3_read");
    _pf.CALL("takum3_read");
    _pf.LDTAKUM3();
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
  node->block()->accept(this, lvl + 2);
  _pf.JMP(mklbl(lbl1));
  _pf.LABEL(mklbl(lbl2));
}

void p6::postfix_writer::do_stop_node(p6::stop_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (_forEnd.size() >= node->level()) {
    size_t ix = _forEnd.size() - node->level();
    _pf.JMP(mklbl(_forEnd[ix]));
  } else {
    error(node->lineno(), "'stop' outside 'while'");
  }
}

void p6::postfix_writer::do_next_node(p6::next_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (_forIni.size() >= node->level()) {
    size_t ix = _forIni.size() - node->level();
    _pf.JMP(mklbl(_forIni[ix]));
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
  // TODO
  ASSERT_SAFE_EXPRESSIONS;
  
  if (_inFunctionBody) {
    error(node->lineno(), "cannot define function in body");
    return;
  }

  // remember symbol so that args and body know
  _function = new_symbol();
  _functions_to_declare.erase(_function->name());  // just in case
  reset_new_symbol();

  _currentBodyRetLabel = mklbl(++_lbl);

  _offset = 8; // prepare for arguments (4: remember to account for return address)
  _symtab.push(); // scope of args

  _context.push(Context::Args);
  if (node->arguments()->size() > 0) {
    for (size_t ix = 0; ix < node->arguments()->size(); ix++) {
      cdk::basic_node *arg = node->arguments()->node(ix);
      if (arg == nullptr) break; // this means an empty sequence of arguments
      arg->accept(this, 0); // the function symbol is at the top of the stack
    }
  }
  _context.pop();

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
  node->block()->accept(this, lvl + 4); // block has its own scope
  os() << "        ;; after body " << std::endl;
  _inFunctionBody = false;
  _returnSeen = false;

  _pf.LABEL(_currentBodyRetLabel);
  _pf.LEAVE();
  _pf.RET();

  _symtab.pop(); // scope of arguments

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

  if (!new_symbol()) return;

  auto function = new_symbol();
  _functions_to_declare.insert(function->name());
  reset_new_symbol();
}

void p6::postfix_writer::do_function_call_node(p6::function_call_node *const node, int lvl) {
  // TODO: check if function
  ASSERT_SAFE_EXPRESSIONS;

  const std::string &id = node->identifier();
  auto symbol = _symtab.find(id);
  if (symbol == nullptr) throw std::string("symbol '" + id + "' is undeclared.");
  if (!symbol->isFunction()) throw std::string("symbol '" + id + "' is not a function.");

  std::shared_ptr<cdk::functional_type> func_type = cdk::functional_type::cast(symbol->type());

  size_t args_size = 0;
  // arguments must be visited in reverse order since the first argument has to be
  // on top of the stack
  for (int ax = node->arguments()->size() - 1; ax >= 0; ax--) {
    cdk::expression_node *arg = dynamic_cast<cdk::expression_node*>(node->arguments()->node(ax));
    arg->accept(this, lvl + 2);

    if (symbol->argument_is_typed(ax, cdk::TYPE_TAKUM3) && arg->is_typed(cdk::TYPE_BALANCED3)) {
      _pf.B2T();
    }

    args_size += arg->type()->size();
  }

  _pf.CALL(node->identifier());

  // TODO: wut is dis??
  _externalFunctionName = std::nullopt;
  if (symbol == nullptr)
    _pf.ADDR(_functionLabels.top());

  if (_externalFunctionName) {
    _pf.CALL(*_externalFunctionName);
    _externalFunctionName = std::nullopt;
  } else {
    _pf.BRANCH();
  }

  if (args_size > 0) {
    _pf.TRASH(args_size);
  }

  if (!node->is_typed(cdk::TYPE_VOID)) {
    _pf.LDFVAL32I();
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.LDTAKUM3();
  } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.LDBALANCED3();
  } else {
    throw std::string("forbidden type");
  }
}

void p6::postfix_writer::do_block_node(block_node* node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  _context.push(Context::Body);
  _symtab.push(); // for block-local variables

  if (node->has_declarations())
    node->declarations()->accept(this, lvl + 2);

  _visitedFinalInstruction = false;

  if (node->has_instructions()) {
    for (size_t i = 0; i < node->instructions()->size(); i++) {
      auto child = node->instructions()->node(i);

      if (_visitedFinalInstruction) {
        std::cerr << node->lineno() << ": unreachable code; further instructions found after a final instruction" << std::endl;
      }

      child->accept(this, lvl + 2);
    }
  }
  _visitedFinalInstruction = false;

  _symtab.pop();
  _context.pop();
}

void p6::postfix_writer::do_return_node(p6::return_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  // symbol is validated in type checker, we are sure it exists
  auto rettype = cdk::functional_type::cast(_function->type())->output(0);
  auto rettype_name = rettype->name();

  if (rettype_name != cdk::TYPE_VOID) {
    // acceptCovariantNode(rettype, node->retval(), lvl + 2);
    node->expression()->accept(this, lvl + 2);
    // TODO: for values bigger than 64 bits alloc space in memory and return pointer
  }

  _pf.JMP(_currentBodyRetLabel);

  _visitedFinalInstruction = true;
}

void p6::postfix_writer::do_address_of_node(p6::address_of_node *const node, int lvl) {
  // TODO: check
  ASSERT_SAFE_EXPRESSIONS;

  // if (node->lvalue()->type() == cdk::TYPE_BALANCED3) {
  //   auto lref = cdk::reference_type::cast(node->lvalue()->type());
  // }
  node->lvalue()->accept(this, lvl + 2);
}

void p6::postfix_writer::do_stack_alloc_node(p6::stack_alloc_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  auto ref = cdk::reference_type::cast(node->type())->referenced();
  node->argument()->accept(this, lvl);

  _pf.INT(std::max(static_cast<size_t>(1), ref->size())); // in case of void, alloc 1 bite
  _pf.MUL();
  _pf.ALLOC();
  _pf.SP();
}

void p6::postfix_writer::do_sizeof_node(p6::sizeof_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  _pf.SINT(node->expression()->type()->size());
}

void p6::postfix_writer::do_variable_node(cdk::variable_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  const std::string &id = node->name();
  auto symbol = _symtab.find(id);

  if (symbol == nullptr) {
    error(node->lineno(), "undeclared variable '" + id + "'");
    _errors = true;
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
  auto function = _functions.size() > 0 ? _functions.top() : nullptr;

  if (node->qualifier() == tFORWARD || node->qualifier() == tEXTERN) {
    if (function == nullptr)
      _functions_to_declare.insert(id);
    else
      error(node->lineno(), ": trying to declare global in block");
    return;
  }

  int offset = 0;
  int typesize = node->type()->size();

  if (_context.top() == Context::Body) {
    _offset -= typesize;
    offset = _offset;
  } else if (_context.top() == Context::Args) {
    offset = _offset;
    _offset += typesize;
  } else {
    offset = 0;
    _functions_to_declare.erase(id);
  }

  auto symbol = new_symbol();
  if (symbol) {
    symbol->offset(offset);
    reset_new_symbol();
  }

  if (_context.top() == Context::Body) {
    if (node->initializer()) {
      node->initializer()->accept(this, lvl);

      if (node->is_typed(cdk::TYPE_STRING) ||
          node->is_typed(cdk::TYPE_POINTER) ||
          node->is_typed(cdk::TYPE_FUNCTIONAL)) {
        _pf.LOCAL(symbol->offset());
        _pf.STINT();

      } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
        if (node->initializer()->is_typed(cdk::TYPE_BALANCED3))
          _pf.B2T();

        _pf.LOCAL(symbol->offset());
        _pf.STTAKUM3();

      } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
        _pf.LOCAL(symbol->offset());
        _pf.STBALANCED3();

      } else {
        error(node->lineno(), ": cannot initialize '" + id + "'");
        _errors = true;
      }
    }

  } else if (function == nullptr) {
    if (node->initializer() == nullptr) {
      _pf.BSS();
      _pf.ALIGN();
      _pf.LABEL(id);
      _pf.SALLOC(typesize);

    } else if (node->is_typed(cdk::TYPE_BALANCED3) ||
               node->is_typed(cdk::TYPE_TAKUM3) ||
               node->is_typed(cdk::TYPE_POINTER) ||
               node->is_typed(cdk::TYPE_FUNCTIONAL) ||
               node->is_typed(cdk::TYPE_STRING)) {
      _pf.DATA();
      _pf.ALIGN();
      _pf.LABEL(id);

      if (node->is_typed(cdk::TYPE_BALANCED3)) {
        auto b3ini = dynamic_cast<cdk::balanced3_node*>(node->initializer());
        if (b3ini) {
          _pf.SBALANCED3(b3ini->value());
        } else {
          error(node->lineno(), ": non-literal initializer for global balanced3 '" + id + "'");
          _errors = true;
        }
      } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
        auto b3ini = dynamic_cast<cdk::balanced3_node*>(node->initializer());
        auto t3ini = dynamic_cast<cdk::takum3_node*>(node->initializer());
        if (b3ini) {
          _pf.STAKUM3(cdk::takum3_type::value_type(b3ini->value()));
        } else if (t3ini) {
          _pf.STAKUM3(t3ini->value());
        } else {
          error(node->lineno(), ": non-literal initializer for global takum3 '" + id + "'");
          _errors = true;
        }
      } else if (node->is_typed(cdk::TYPE_STRING)) {
        auto strini = dynamic_cast<cdk::string_node*>(node->initializer());
        if (strini) {
          _pf.SSTRING(std::string(strini->value()));
        } else {
          error(node->lineno(), ": non-literal initializer for global string '" + id + "'");
          _errors = true;
        }
      } else {
        node->initializer()->accept(this, lvl);
      }
    } else {
      error(node->lineno(), ": '" + id + "' has unexpected initializer");
      _errors = true;
    }
  }
}

//---------------------------------------------------------------------------

// void p6::postfix_writer::do_declaration_node(p6::declaration_node const node, int lvl) {
//   ASSERT_SAFE_EXPRESSIONS;
  
//   auto symbol = new_symbol();
//   reset_new_symbol();

//   int offset = 0;
//   int typesize = node->type()->size(); // in bytes
//   if (_inFunctionArgs) {
//     offset = _offset;
//     _offset += typesize;
//   } else if (inFunction()) {
//     _offset -= typesize;
//     offset = _offset;
//   } else {
//     // global variable
//     offset = 0;
//   }
//   symbol->offset(offset);

//   // function local variables have to be handled separately
//   if (inFunction()) {
//     // nothing to do for function args or local variables without initializer
//     if (_inFunctionArgs || node->initializer() == nullptr) {
//       return;
//     }

//     acceptCovariantNode(node->type(), node->initializer(), lvl);
//     if (node->is_typed(cdk::TYPE_TAKUM3)) {
//       _pf.LOCAL(symbol->offset());
//       _pf.STDOUBLE();
//     } else {
//       _pf.LOCAL(symbol->offset());
//       _pf.STINT();
//     }

//     return;
//   }

//   if (symbol->qualifier() == tFORWARD || symbol->qualifier() == tFOREIGN) {
//     _externalFunctionsToDeclare.insert(symbol->name());
//     return;
//   }

//   _externalFunctionsToDeclare.erase(symbol->name());

//   if (node->initializer() == nullptr) {
//     _pf.BSS();
//     _pf.ALIGN();

//     if (symbol->qualifier() == tPUBLIC) {
//       _pf.GLOBAL(symbol->name(), _pf.OBJ());
//     }

//     _pf.LABEL(symbol->name());
//     _pf.SALLOC(typesize);
//     return;
//   }

//   if (!isInstanceOf<cdk::integer_node, cdk::double_node, cdk::string_node,
//         p6::nullptr_node, p6::function_node>(node->initializer())) {
//     THROW_ERROR("non-literal initializer for global variable '" + symbol->name() + "'");
//   }

//   _pf.DATA();
//   _pf.ALIGN();

//   if (symbol->qualifier() == tPUBLIC) {
//     _pf.GLOBAL(symbol->name(), _pf.OBJ());
//   }

//   _pf.LABEL(symbol->name());

//   if (node->is_typed(cdk::TYPE_TAKUM3) && node->initializer()->is_typed(cdk::TYPE_BALANCED3)) {
//     // The global declaration `double d = 1;` has to alloc a double and not an integer,
//     // so we can't visit the integer_node.
//     auto int_node = dynamic_cast<cdk::integer_node*>(node->initializer());
//     _pf.SDOUBLE(int_node->value());
//   } else {
//     node->initializer()->accept(this, lvl);
//   }
// }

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
  node->index()->accept(this, lvl + 2);
  _pf.INT(node->type()->size());
  _pf.MUL();
  _pf.ADD();
}
