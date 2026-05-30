#include <string>
#include <sstream>
#include "targets/type_checker.h"
#include "targets/postfix_writer.h"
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
void p6::postfix_writer::do_not_node(cdk::not_node * const node, int lvl) {
  // EMPTY
}
void p6::postfix_writer::do_and_node(cdk::and_node * const node, int lvl) {
  // EMPTY
}
void p6::postfix_writer::do_or_node(cdk::or_node * const node, int lvl) {
  // EMPTY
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
  _pf.NEG(); // 2-complement
}

void p6::postfix_writer::do_unary_plus_node(cdk::unary_plus_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl); // determine the value
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_add_node(cdk::add_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.ADD();
}
void p6::postfix_writer::do_sub_node(cdk::sub_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.SUB();
}
void p6::postfix_writer::do_mul_node(cdk::mul_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.MUL();
}
void p6::postfix_writer::do_div_node(cdk::div_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.DIV();
}
void p6::postfix_writer::do_mod_node(cdk::mod_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.MOD();
}
void p6::postfix_writer::do_lt_node(cdk::lt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.LT();
}
void p6::postfix_writer::do_le_node(cdk::le_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.LE();
}
void p6::postfix_writer::do_ge_node(cdk::ge_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.GE();
}
void p6::postfix_writer::do_gt_node(cdk::gt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.GT();
}
void p6::postfix_writer::do_ne_node(cdk::ne_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.NE();
}
void p6::postfix_writer::do_eq_node(cdk::eq_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.EQ();
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_variable_node(cdk::variable_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  // simplified generation: all variables are global
  _pf.ADDR(node->name());
}

void p6::postfix_writer::do_rvalue_node(cdk::rvalue_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->lvalue()->accept(this, lvl);
  _pf.LDINT(); // depends on type size
}

void p6::postfix_writer::do_assignment_node(cdk::assignment_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->rvalue()->accept(this, lvl); // determine the new value
  _pf.DUP32();
  if (new_symbol() == nullptr) {
    node->lvalue()->accept(this, lvl); // where to store the value
  } else {
    _pf.DATA(); // variables are all global and live in DATA
    _pf.ALIGN(); // make sure we are aligned
    _pf.LABEL(new_symbol()->name()); // name variable location
    reset_new_symbol();
    _pf.SINT(0); // initialize it to 0 (zero)
    _pf.TEXT(); // return to the TEXT segment
    node->lvalue()->accept(this, lvl);  //DAVID: bah!
  }
  _pf.STINT(); // store the value at address
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_program_node(p6::program_node * const node, int lvl) {
  // Note that Simple doesn't have functions. Thus, it doesn't need
  // a function node. However, it must start in the main function.
  // The ProgramNode (representing the whole program) doubles as a
  // main function node.

  // generate the main function (RTS mandates that its name be "_main")
  _pf.TEXT();
  _pf.ALIGN();
  _pf.GLOBAL("_main", _pf.FUNC());
  _pf.LABEL("_main");
  _pf.ENTER(0);  // Simple doesn't implement local variables

  _functionLabels.push("_main");
  node->block()->accept(this, lvl);
  _functionLabels.pop();

  // end the main function
  _pf.INT(0);
  _pf.STFVAL32I();
  _pf.LEAVE();
  _pf.RET();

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
  if (node->argument()->is_typed(cdk::TYPE_INT)) {
    _pf.TRASH(4); // delete the evaluated value
  } else if (node->argument()->is_typed(cdk::TYPE_STRING)) {
    _pf.TRASH(4); // delete the evaluated value's address
  } else {
    std::cerr << "ERROR: CANNOT HAPPEN!" << std::endl;
    exit(1);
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
      }
  }

  if (node->newline()) {
    _externalFunctionsToDeclare.insert("println");
    _pf.CALL("println");
  }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_read_node(p6::read_node * const node, int lvl) {
  // ASSERT_SAFE_EXPRESSIONS;
  // _pf.CALL("readi");
  // _pf.LDFVAL32I();
  // node->accept(this, lvl);
  // _pf.STINT();

  // OG below
  // ASSERT_SAFE_EXPRESSIONS;
  // auto arg = node->argument();
  // if (arg->is_typed(cdk::TYPE_TAKUM3)) {
  //   arg->accept(this, lvl); // push destination address
  //   _pf.CALL("takum3_read"); // takum3_read(takum3_t *result) — explicit sret
  //   _pf.TRASH(4); // pop the pointer argument
  // } else {
  //   _pf.CALL("balanced3_read");
  //   _pf.LDFVAL64I(); // balanced3 result is returned in eax:edx
  //   arg->accept(this, lvl);
  //   _pf.STBALANCED3();
  // }
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_while_node(p6::while_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl1, lbl2;
  _pf.LABEL(mklbl(lbl1 = ++_lbl));
  node->condition()->accept(this, lvl);
  _pf.DUP32();
  _pf.INT(1);
  _pf.EQ();
  _pf.JZ(mklbl(lbl2 = ++_lbl));
  _pf.TRASH(4);
  node->block()->accept(this, lvl + 2);
  _pf.JMP(mklbl(lbl1));
  _pf.LABEL(mklbl(lbl2));
}

void p6::postfix_writer::do_stop_node(p6::stop_node *const node, int lvl) {
  // TODO
}

void p6::postfix_writer::do_next_node(p6::next_node *const node, int lvl) {
  // TODO
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_if_node(p6::if_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl1;
  node->condition()->accept(this, lvl);
  _pf.JZ(mklbl(lbl1 = ++_lbl));
  node->block()->accept(this, lvl + 2);
  _pf.LABEL(mklbl(lbl1));
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_if_else_node(p6::if_else_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl1, lbl2;
  node->condition()->accept(this, lvl);
  _pf.JZ(mklbl(lbl1 = ++_lbl));
  node->thenblock()->accept(this, lvl + 2);
  _pf.JMP(mklbl(lbl2 = ++_lbl));
  _pf.LABEL(mklbl(lbl1));
  node->elseblock()->accept(this, lvl + 2);
  _pf.LABEL(mklbl(lbl1 = lbl2));
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_function_definition_node(p6::function_definition_node *const node, int lvl) {
  // TODO
}

void p6::postfix_writer::do_function_declaration_node(p6::function_declaration_node *const node, int lvl) {
  // TODO
}

void p6::postfix_writer::do_function_call_node(p6::function_call_node *const node, int lvl) {
  // TODO: check if function
  ASSERT_SAFE_EXPRESSIONS;

  const std::string &id = node->identifier();
  auto symbol = _symtab.find(id);
  if (symbol == nullptr) throw std::string("symbol '" + id + "' is undeclared.");
  // if (!symbol->isFunction()) throw std::string("symbol '" + id + "' is not a function.");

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
  // _externalFunctionName = std::nullopt;
  // if (symbol == nullptr)
  //   _pf.ADDR(_functionLabels.top());

  // if (_externalFunctionName) {
  //   _pf.CALL(*_externalFunctionName);
  //   _externalFunctionName = std::nullopt;
  // } else {
  //   _pf.BRANCH();
  // }

  if (args_size > 0) {
    _pf.TRASH(args_size);
  }

  if (!node->is_typed(cdk::TYPE_VOID)) {
    _pf.LDFVAL32I();
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.LDFVAL64F();
  } else if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.LDFVAL64I();
  } else {
    throw std::string("forbidden type");
  }
}

void p6::postfix_writer::do_block_node(block_node* node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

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
}

void p6::postfix_writer::do_return_node(p6::return_node *const node, int lvl) {
  // TODO
}

void p6::postfix_writer::do_address_of_node(p6::address_of_node *const node, int lvl) {
  // TODO
}

void p6::postfix_writer::do_stack_alloc_node(p6::stack_alloc_node *const node, int lvl) {
  // TODO
  // Og impl bellow
  // ASSERT_SAFE
  // ;
  // node->argument()->accept(this, lvl);
  // _pf.INT(3);
  // _pf.SHTL();
  // _pf.ALLOC(); // allocate
  // _pf.SP(); // put base pointer in stack
}

void p6::postfix_writer::do_sizeof_node(p6::sizeof_node *const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  _pf.INT(node->expression()->type()->size());
}

void p6::postfix_writer::do_variable_declaration_node(p6::variable_declaration_node *const node, int lvl) {
  // TODO
}

void p6::postfix_writer::do_null_node(p6::null_node *const node, int lvl) {
  if (inFunction()) {
    _pf.INT(0);
  } else {
    _pf.SINT(0);
  }
}

void p6::postfix_writer::do_index_node(p6::index_node *const node, int lvl) {
  // TODO
}