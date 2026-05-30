#include <string>
#include "targets/type_checker.h"
#include ".auto/all_nodes.h"  // automatically generated
#include <cdk/types/primitive_type.h>

#define ASSERT_UNSPEC { if (node->type() != nullptr && !node->is_typed(cdk::TYPE_UNSPEC)) return; }

//---------------------------------------------------------------------------

void p6::type_checker::do_sequence_node(cdk::sequence_node *const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++) {
    node->node(i)->accept(this, lvl);
  }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_return_node(p6::return_node *const node, int lvl) {
  if (node->expression() != nullptr) node->expression()->accept(this, lvl);
}

//---------------------------------------------------------------------------

void p6::type_checker::do_nil_node(cdk::nil_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_data_node(cdk::data_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_double_node(cdk::double_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_balanced3_node(cdk::balanced3_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
}
void p6::type_checker::do_posit3_node(cdk::posit3_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_takum3_node(cdk::takum3_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(16, cdk::TYPE_TAKUM3));
}
void p6::type_checker::do_not_node(cdk::not_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_and_node(cdk::and_node *const node, int lvl) {
  // EMPTY
}
void p6::type_checker::do_or_node(cdk::or_node *const node, int lvl) {
  // EMPTY
}

//---------------------------------------------------------------------------

void p6::type_checker::do_integer_node(cdk::integer_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
}

void p6::type_checker::do_string_node(cdk::string_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(4, cdk::TYPE_STRING));
}

//---------------------------------------------------------------------------

void p6::type_checker::processUnaryExpression(cdk::unary_operation_node *const node, int lvl) {
  // TODO: check accept_doubles
  ASSERT_UNSPEC;

  node->argument()->accept(this, lvl + 2);

  if (!node->argument()->is_typed(cdk::TYPE_INT) || !node->argument()->is_typed(cdk::TYPE_BALANCED3) ||
  !node->argument()->is_typed(cdk::TYPE_TAKUM3)) {
    throw std::string("wrong type in argument of unary expression");
  }

  if (node->argument()->is_typed(cdk::TYPE_INT)) {
    node->argument()->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
  } else if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    node->argument()->type(cdk::primitive_type::create(4, cdk::TYPE_BALANCED3));
  } else if (node->argument()->is_typed(cdk::TYPE_TAKUM3)) {
    node->argument()->type(cdk::primitive_type::create(4, cdk::TYPE_TAKUM3));
  }

  node->type(node->argument()->type());
}

void p6::type_checker::do_unary_minus_node(cdk::unary_minus_node *const node, int lvl) {
  processUnaryExpression(node, lvl);
}

void p6::type_checker::do_unary_plus_node(cdk::unary_plus_node *const node, int lvl) {
  processUnaryExpression(node, lvl);
}

//---------------------------------------------------------------------------

void p6::type_checker::processBinaryExpression(cdk::binary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  if (!node->left()->is_typed(cdk::TYPE_INT)) throw std::string("wrong type in left argument of binary expression");

  node->right()->accept(this, lvl + 2);
  if (!node->right()->is_typed(cdk::TYPE_INT)) throw std::string("wrong type in right argument of binary expression");

  // in Simple, expressions are always int
  node->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
}

void p6::type_checker::do_add_node(cdk::add_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_sub_node(cdk::sub_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_mul_node(cdk::mul_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_div_node(cdk::div_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_mod_node(cdk::mod_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_lt_node(cdk::lt_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_le_node(cdk::le_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_ge_node(cdk::ge_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_gt_node(cdk::gt_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_ne_node(cdk::ne_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}
void p6::type_checker::do_eq_node(cdk::eq_node *const node, int lvl) {
  processBinaryExpression(node, lvl);
}

//---------------------------------------------------------------------------

void p6::type_checker::do_variable_node(cdk::variable_node *const node, int lvl) {
  ASSERT_UNSPEC;
  const std::string &id = node->name();
  std::shared_ptr<p6::symbol> symbol = _symtab.find(id);

  if (symbol != nullptr) {
    node->type(symbol->type());
  } else {
    throw id;
  }
}

void p6::type_checker::do_rvalue_node(cdk::rvalue_node *const node, int lvl) {
  ASSERT_UNSPEC;
  try {
    node->lvalue()->accept(this, lvl);
    node->type(node->lvalue()->type());
  } catch (const std::string &id) {
    throw "undeclared variable '" + id + "'";
  }
}

void p6::type_checker::do_assignment_node(cdk::assignment_node *const node, int lvl) {
  ASSERT_UNSPEC;

  node->lvalue()->accept(this, lvl);
  node->rvalue()->accept(this, lvl);

  if (node->rvalue()->is_typed(cdk::TYPE_UNSPEC)) {
    node->rvalue()->type(node->lvalue()->type());
  } else if (node->rvalue()->is_typed(cdk::TYPE_POINTER) && node->lvalue()->is_typed(cdk::TYPE_POINTER)) {
    auto lref = cdk::reference_type::cast(node->lvalue()->type());
    auto rref = cdk::reference_type::cast(node->rvalue()->type());

    if (rref->referenced()->name() == cdk::TYPE_UNSPEC
          || rref->referenced()->name() == cdk::TYPE_VOID
          || lref->referenced()->name() == cdk::TYPE_VOID) {
      node->rvalue()->type(node->lvalue()->type());
    }
  }

  if (node->lvalue()->type() != node->rvalue()->type())
    throw std::string("wrong types in assignment");

  node->type(node->lvalue()->type());
}

// --------------------------------------------------------------------------

void p6::type_checker::do_stop_node(p6::stop_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_next_node(p6::next_node *const node, int lvl) {
  // EMPTY
}

//---------------------------------------------------------------------------

void p6::type_checker::do_program_node(p6::program_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_evaluation_node(p6::evaluation_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
}

void p6::type_checker::do_print_node(p6::print_node *const node, int lvl) {
  for (size_t i = 0; i < node->arguments()->size(); i++) {
    auto child = dynamic_cast<cdk::expression_node*>(node->arguments()->node(i));

    child->accept(this, lvl);

    if (child->is_typed(cdk::TYPE_UNSPEC)) {
      child->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
    } else if (!child->is_typed(cdk::TYPE_INT) && !child->is_typed(cdk::TYPE_DOUBLE)
          && !child->is_typed(cdk::TYPE_STRING)) {
      throw std::string("wrong type for argument " + std::to_string(i + 1) + " of print instruction");
    }
  }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_read_node(p6::read_node *const node, int lvl) {
  try {
    node->accept(this, lvl);
  } catch (const std::string &id) {
    throw "undeclared variable '" + id + "'";
  }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_while_node(p6::while_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
}

//---------------------------------------------------------------------------

void p6::type_checker::do_if_node(p6::if_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
}

void p6::type_checker::do_if_else_node(p6::if_else_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
}

//---------------------------------------------------------------------------

void p6::type_checker::do_function_call_node(p6::function_call_node *const node, int lvl) {
  ASSERT_UNSPEC;

  const std::string &id = node->identifier();
  auto symbol = _symtab.find(id);
  if (symbol == nullptr) throw std::string("symbol '" + id + "' is undeclared.");
  if (!symbol->isFunction()) throw std::string("symbol '" + id + "' is not a function.");

  if (symbol->is_typed(cdk::TYPE_STRUCT)) {
    // declare return variable for passing to function call
    const std::string return_var_name = "$return_" + id;
    auto return_symbol = p6::make_symbol(false, symbol->qualifier(), symbol->type(), return_var_name, false, false);
    if (_symtab.insert(return_var_name, return_symbol)) {
    } else {
      // if already declared, ignore new insertion
    }
  }

  node->type(symbol->type());

  if (node->arguments()->size() == symbol->number_of_arguments()) {
    node->arguments()->accept(this, lvl + 4);
    for (size_t ax = 0; ax < node->arguments()->size(); ax++) {
      if (node->argument(ax)->type() == symbol->argument_type(ax)) continue;
      if (symbol->argument_is_typed(ax, cdk::TYPE_DOUBLE) && node->argument(ax)->is_typed(cdk::TYPE_INT)) continue;
      throw std::string("type mismatch for argument " + std::to_string(ax + 1) + " of '" + id + "'.");
    }
  } else {
    throw std::string(
        "number of arguments in call (" + std::to_string(node->arguments()->size()) + ") must match declaration ("
            + std::to_string(symbol->number_of_arguments()) + ").");
  }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_function_declaration_node(p6::function_declaration_node *const node, int lvl) {
  // ASSERT_SAFE_EXPRESSIONS;

  // std::string id;

  // // "fix" naming issues...
  // if (node->identifier() == "p6")
  //   id = "_main";
  // else if (node->identifier() == "_main")
  //   id = "._main";
  // else
  //   id = node->identifier();

  // // remember symbol so that args know
  // auto function = p6::make_symbol(false, node->qualifier(), node->type(), id, false, true, true);

  // std::vector < std::shared_ptr < cdk::basic_type >> argtypes;
  // for (size_t ax = 0; ax < node->arguments()->size(); ax++)
  //   argtypes.push_back(node->argument(ax)->type());
  // function->set_argument_types(argtypes);

  // std::shared_ptr<p6::symbol> previous = _symtab.find(function->name());
  // if (previous) {
  //   if (false /*DAVID: FIXME: should verify fields*/) {
  //     throw std::string("conflicting declaration for '" + function->name() + "'");
  //   }
  // } else {
  //   _symtab.insert(function->name(), function);
  //   _parent->set_new_symbol(function);
  // }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_function_definition_node(p6::function_definition_node *const node, int lvl) {
  ASSERT_UNSPEC;

  std::string id;

  // "fix" naming issues...
  if (node->identifier() == "p6")
    id = "_main";
  else if (node->identifier() == "_main")
    id = "._main";
  else
    id = node->identifier();

  _inBlockReturnType = nullptr;

  // remember symbol so that args know
  auto function = p6::make_symbol(false, node->qualifier(), node->type(), id, false, true);

  std::vector < std::shared_ptr < cdk::basic_type >> argtypes;
  for (size_t ax = 0; ax < node->arguments()->size(); ax++)
    argtypes.push_back(node->argument(ax)->type());
  function->set_argument_types(argtypes);

  std::shared_ptr<p6::symbol> previous = _symtab.find(function->name());
  if (previous) {
    if (previous->forward()
        && ((previous->qualifier() == tPUBLIC && node->qualifier() == tPUBLIC)
            || (previous->qualifier() == tPRIVATE && node->qualifier() == tPRIVATE))) {
      _symtab.replace(function->name(), function);
      _parent->set_new_symbol(function);
    } else {
      throw std::string("conflicting definition for '" + function->name() + "'");
    }
  } else {
    _symtab.insert(function->name(), function);
    _parent->set_new_symbol(function);
  }
}

void p6::type_checker::do_block_node(block_node* node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_address_of_node(p6::address_of_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->lvalue()->accept(this, lvl + 2);
  node->type(cdk::reference_type::create(4, node->lvalue()->type()));
}

void p6::type_checker::do_stack_alloc_node(p6::stack_alloc_node *const node, int lvl) {
  // TODO
  // Og impl bellow
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);
  if (!node->argument()->is_typed(cdk::TYPE_INT)) {
    throw std::string("integer expression expected in allocation expression");
  }
  //DAVID TODO FIXME
  auto mytype = cdk::reference_type::create(4, cdk::primitive_type::create(8, cdk::TYPE_DOUBLE));
  node->type(mytype);
}

void p6::type_checker::do_sizeof_node(p6::sizeof_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->expression()->accept(this, lvl + 2);

  if (node->expression()->is_typed(cdk::TYPE_UNSPEC)) {
    node->expression()->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
  }

  node->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
}

void p6::type_checker::do_variable_declaration_node(p6::variable_declaration_node *const node, int lvl) {
  ASSERT_UNSPEC;

  auto symbol = _symtab.find(node->identifier());

  if (symbol == nullptr) {
    throw std::string("undeclared variable '" + node->identifier() + "'");
  }

  node->type(symbol->type());
}

void p6::type_checker::do_null_node(p6::null_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::reference_type::create(4, nullptr));
}

void p6::type_checker::do_index_node(p6::index_node *const node, int lvl) {
  ASSERT_UNSPEC;
  std::shared_ptr < cdk::reference_type > btype;

  if (node->base()) {
    node->base()->accept(this, lvl + 2);
    btype = cdk::reference_type::cast(node->base()->type());
    if (!node->base()->is_typed(cdk::TYPE_POINTER)) throw std::string("pointer expression expected in index left-value");
  } else {
    btype = cdk::reference_type::cast(_function->type());
    if (!_function->is_typed(cdk::TYPE_POINTER)) throw std::string("return pointer expression expected in index left-value");
  }

  node->index()->accept(this, lvl + 2);
  if (!node->index()->is_typed(cdk::TYPE_INT)) throw std::string("integer expression expected in left-value index");

  node->type(btype->referenced());
}
