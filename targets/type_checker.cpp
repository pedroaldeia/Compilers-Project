#include <string>
#include "targets/type_checker.h"
#include ".auto/all_nodes.h"  // automatically generated
#include <cdk/types/primitive_type.h>
#include "targets/fix_function_name.h"

#define ASSERT_UNSPEC { if (node->type() != nullptr && !node->is_typed(cdk::TYPE_UNSPEC)) return; }

bool p6::type_checker::compareTypes(std::shared_ptr<cdk::basic_type> left,
      std::shared_ptr<cdk::basic_type> right, bool lax) {

  if (left == nullptr || right == nullptr) {
    return false;
  }

  if (left->name() == cdk::TYPE_UNSPEC || right->name() == cdk::TYPE_UNSPEC) {
    return false;

  } else if (left->name() == cdk::TYPE_FUNCTIONAL) {
    if (right->name() != cdk::TYPE_FUNCTIONAL) {
      return false;
    }

    auto left_func = cdk::functional_type::cast(left);
    auto right_func = cdk::functional_type::cast(right);

    if (left_func->input_length() != right_func->input_length() ||
        left_func->output_length() != right_func->output_length()) {
      return false;
    }

    for (size_t i = 0; i < left_func->input_length(); i++) {
      if (!compareTypes(left_func->input(i), right_func->input(i), lax)) {
        return false;
      }
    }

    for (size_t i = 0; i < left_func->output_length(); i++) {
      if (!compareTypes(left_func->output(i), right_func->output(i), lax)) {
        return false;
      }
    }

    return true;

  } else if (right->name() == cdk::TYPE_FUNCTIONAL) {
    return false;

  } else if (left->name() == cdk::TYPE_POINTER) {
    if (right->name() != cdk::TYPE_POINTER) {
      return false;
    }

    auto lref = cdk::reference_type::cast(left)->referenced();
    auto rref = cdk::reference_type::cast(right)->referenced();

    if (lref == nullptr || rref == nullptr) {
      return true; // null-like pointer compatibility
    }

    if (lref->name() == cdk::TYPE_VOID || rref->name() == cdk::TYPE_VOID) {
      return true;
    }

    return compareTypes(lref, rref, false);

  } else if (right->name() == cdk::TYPE_POINTER) {
    return false;

  } else if (lax && left->name() == cdk::TYPE_TAKUM3) {
    return right->name() == cdk::TYPE_TAKUM3 ||
           right->name() == cdk::TYPE_BALANCED3;

  } else {
    return left->name() == right->name();
  }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_sequence_node(cdk::sequence_node *const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++) {
    node->node(i)->accept(this, lvl);
  }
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

//---------------------------------------------------------------------------

void p6::type_checker::do_integer_node(cdk::integer_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_string_node(cdk::string_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(4, cdk::TYPE_STRING));
}

//---------------------------------------------------------------------------

void p6::type_checker::processUnaryExpression(cdk::unary_operation_node *const node, int lvl, bool acceptReal) {
  ASSERT_UNSPEC;

  node->argument()->accept(this, lvl + 2);

  if (node->argument()->is_typed(cdk::TYPE_UNSPEC)) {
    node->argument()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
  } else if (!node->argument()->is_typed(cdk::TYPE_BALANCED3)
        && !(acceptReal && node->argument()->is_typed(cdk::TYPE_TAKUM3))) {
    throw std::string("wrong type in argument of unary expression");
  }

  node->type(node->argument()->type());
}

void p6::type_checker::do_unary_minus_node(cdk::unary_minus_node *const node, int lvl) {
  processUnaryExpression(node, lvl, true);
}

void p6::type_checker::do_unary_plus_node(cdk::unary_plus_node *const node, int lvl) {
  processUnaryExpression(node, lvl, true);
}

void p6::type_checker::do_not_node(cdk::not_node *const node, int lvl) {
  processUnaryExpression(node, lvl, false);
}

//---------------------------------------------------------------------------

void p6::type_checker::processBinaryArithmeticExpression(cdk::binary_operation_node *const node, int lvl,
bool acceptReal, bool acceptOnePointer, bool acceptBothPointers) {
  ASSERT_UNSPEC;

  node->left()->accept(this, lvl + 2);

  if (node->left()->is_typed(cdk::TYPE_BALANCED3) || node->left()->is_typed(cdk::TYPE_UNSPEC)) {
    node->right()->accept(this, lvl + 2);

    if (node->right()->is_typed(cdk::TYPE_BALANCED3) || (acceptReal && node->right()->is_typed(cdk::TYPE_TAKUM3))) {
      node->type(node->right()->type());
    } else if (node->right()->is_typed(cdk::TYPE_UNSPEC)) {
      node->right()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
      node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
    } else if (acceptOnePointer && node->right()->is_typed(cdk::TYPE_POINTER)) {
      node->type(node->right()->type());

      if (node->left()->is_typed(cdk::TYPE_UNSPEC)) {
        node->left()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
      }
    } else {
      throw std::string("wrong type in right argument of arithmetic binary expression");
    }

    if (node->left()->is_typed(cdk::TYPE_UNSPEC)) {
      node->left()->type(node->type());
    }
  } else if (acceptReal && node->left()->is_typed(cdk::TYPE_TAKUM3)) {
    node->right()->accept(this, lvl + 2);

    if (node->right()->is_typed(cdk::TYPE_BALANCED3) || node->right()->is_typed(cdk::TYPE_TAKUM3)) {
      node->type(cdk::primitive_type::create(16, cdk::TYPE_TAKUM3));
    } else if (node->right()->is_typed(cdk::TYPE_UNSPEC)) {
      node->right()->type(cdk::primitive_type::create(16, cdk::TYPE_TAKUM3));
      node->type(cdk::primitive_type::create(16, cdk::TYPE_TAKUM3));
    } else {
      throw std::string("wrong type in right argument of arithmetic binary expression");
    }
  } else if (acceptOnePointer && node->left()->is_typed(cdk::TYPE_POINTER)) {
    node->right()->accept(this, lvl + 2);

    if (node->right()->is_typed(cdk::TYPE_BALANCED3)) {
      node->type(node->left()->type());
    } else if (node->right()->is_typed(cdk::TYPE_UNSPEC)) {
      node->right()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
      node->type(node->left()->type());
    } else if (acceptBothPointers && compareTypes(node->left()->type(), node->right()->type(), false)) {
      node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
    } else {
      throw std::string("wrong type in right argument of arithmetic binary expression");
    }
  } else {
    throw std::string("wrong type in left argument of arithmetic binary expression");
  }
}

void p6::type_checker::do_add_node(cdk::add_node *const node, int lvl) {
  processBinaryArithmeticExpression(node, lvl, true, true, false);
}

void p6::type_checker::do_sub_node(cdk::sub_node *const node, int lvl) {
  processBinaryArithmeticExpression(node, lvl, true, true, true);
}

void p6::type_checker::do_mul_node(cdk::mul_node *const node, int lvl) {
  processBinaryArithmeticExpression(node, lvl, true, false, false);
}

void p6::type_checker::do_div_node(cdk::div_node *const node, int lvl) {
  processBinaryArithmeticExpression(node, lvl, true, false, false);
}

void p6::type_checker::do_mod_node(cdk::mod_node *const node, int lvl) {
  processBinaryArithmeticExpression(node, lvl, false, false, false);
}

//---------------------------------------------------------------------------

void p6::type_checker::processBinaryComparisonExpression(cdk::binary_operation_node *const node, int lvl, bool acceptReal, bool acceptPointers) {
  ASSERT_UNSPEC;

  node->left()->accept(this, lvl + 2);

  if (node->left()->is_typed(cdk::TYPE_BALANCED3)) {
    node->right()->accept(this, lvl + 2);

    if (node->right()->is_typed(cdk::TYPE_UNSPEC)) {
      node->right()->type(node->left()->type());
    } else if (!node->right()->is_typed(cdk::TYPE_BALANCED3)
          && !(acceptReal && node->right()->is_typed(cdk::TYPE_TAKUM3))
          && !(acceptPointers && node->right()->is_typed(cdk::TYPE_POINTER))) {
      throw std::string("wrong type in right argument of comparison binary expression");
    }
  } else if (acceptReal && node->left()->is_typed(cdk::TYPE_TAKUM3)) {
    node->right()->accept(this, lvl + 2);

    if (node->right()->is_typed(cdk::TYPE_UNSPEC)) {
      node->right()->type(node->left()->type());
    } else if (!node->right()->is_typed(cdk::TYPE_BALANCED3) && !node->right()->is_typed(cdk::TYPE_TAKUM3)) {
      throw std::string("wrong type in right argument of comparison binary expression");
    }
  } else if (acceptPointers && node->left()->is_typed(cdk::TYPE_POINTER)) {
    node->right()->accept(this, lvl + 2);

    if (node->right()->is_typed(cdk::TYPE_UNSPEC)) {
      node->right()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
    } else if (!node->right()->is_typed(cdk::TYPE_BALANCED3) && !node->right()->is_typed(cdk::TYPE_POINTER)) {
      throw std::string("wrong type in right argument of comparison binary expression");
    }
  } else if (node->left()->is_typed(cdk::TYPE_UNSPEC)) {
    node->right()->accept(this, lvl + 2);

    if (node->right()->is_typed(cdk::TYPE_UNSPEC)) {
      node->left()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
      node->right()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
    } else if (node->right()->is_typed(cdk::TYPE_POINTER)) {
      if (!acceptPointers)
        throw std::string("wrong type in right argument of comparison binary expression");
      node->left()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
    } else if (node->right()->is_typed(cdk::TYPE_BALANCED3) || (acceptReal && node->right()->is_typed(cdk::TYPE_TAKUM3))) {
      node->left()->type(node->right()->type());
    } else {
      throw std::string("wrong type in right argument of comparison binary expression");
    }
  } else {
    throw std::string("wrong type in left argument of comparison binary expression");
  }

  node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
}

void p6::type_checker::do_and_node(cdk::and_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, false, false);
}

void p6::type_checker::do_or_node(cdk::or_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, false, false);
}

void p6::type_checker::do_lt_node(cdk::lt_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, true, false);
}

void p6::type_checker::do_le_node(cdk::le_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, true, false);
}

void p6::type_checker::do_ge_node(cdk::ge_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, true, false);
}

void p6::type_checker::do_gt_node(cdk::gt_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, true, false);
}

void p6::type_checker::do_ne_node(cdk::ne_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, true, true);
}

void p6::type_checker::do_eq_node(cdk::eq_node *const node, int lvl) {
  processBinaryComparisonExpression(node, lvl, true, true);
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

    if (rref->referenced() == nullptr
          || rref->referenced()->name() == cdk::TYPE_UNSPEC
          || rref->referenced()->name() == cdk::TYPE_VOID
          || lref->referenced()->name() == cdk::TYPE_VOID) {
      node->rvalue()->type(node->lvalue()->type());
    }
  }

  if (node->lvalue()->type() != node->rvalue()->type()){
    if (!(node->lvalue()->is_typed(cdk::TYPE_TAKUM3) && node->rvalue()->is_typed(cdk::TYPE_BALANCED3)))
      throw std::string("wrong types in assignment");
  }

  node->type(node->lvalue()->type());
}

// --------------------------------------------------------------------------

void p6::type_checker::do_stop_node(p6::stop_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_next_node(p6::next_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_return_node(p6::return_node *const node, int lvl) {
  if (_function == nullptr) {
    if (node->expression()) node->expression()->accept(this, lvl + 2);
    return;
  }

  std::shared_ptr<cdk::functional_type> functype =
      cdk::functional_type::cast(_function->type());

  auto rettype = functype->output(0);
  auto rettype_name = rettype->name();

  if (node->expression() == nullptr) {
    if (rettype_name != cdk::TYPE_VOID) {
      throw std::string("no return value specified for non-void function");
    }
    return;
  }

  if (rettype_name == cdk::TYPE_VOID) {
    throw std::string("return value specified for void function");
  }

  node->expression()->accept(this, lvl + 2);

  if (!compareTypes(rettype, node->expression()->type(), true)) {
    throw std::string("wrong type for return expression");
  }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_program_node(p6::program_node *const node, int lvl) {
  // The program node doubles as the main function, so we need to set up the function context
  // so that return statements are allowed at the top level.
  auto oldFunction = _function;
  
  _function = p6::make_symbol(false, tPUBLIC, node->type(), "_main", false, true);
  
  node->block()->accept(this, lvl);
  
  _function = oldFunction;
}

void p6::type_checker::do_evaluation_node(p6::evaluation_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
}

void p6::type_checker::do_print_node(p6::print_node *const node, int lvl) {
  for (size_t i = 0; i < node->arguments()->size(); i++) {
    auto child = dynamic_cast<cdk::expression_node*>(node->arguments()->node(i));

    child->accept(this, lvl);

    if (child->is_typed(cdk::TYPE_UNSPEC)) {
      try {
        child->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
      } catch(const std::string _) {
        throw std::string("unspecified type for argument " + std::to_string(i + 1) + " of print instruction");
      }
    }

    if (!child->is_typed(cdk::TYPE_BALANCED3) &&
        !child->is_typed(cdk::TYPE_TAKUM3) &&
        !child->is_typed(cdk::TYPE_STRING)) {
      throw std::string("wrong type for argument " + std::to_string(i + 1) + " of print instruction");
    }
  }
}

//---------------------------------------------------------------------------

void p6::type_checker::do_read_node(p6::read_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(0, cdk::TYPE_UNSPEC));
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

  const std::string id = fix_function_name(node->identifier());

  auto symbol = _symtab.find(id);
  if (symbol == nullptr)
    throw std::string("symbol '" + id + "' is undeclared.");

  if (!symbol->isFunction())
    throw std::string("symbol '" + id + "' is not a function.");

  auto functype = cdk::functional_type::cast(symbol->type());

  if (node->arguments()->size() != symbol->number_of_arguments()) {
    throw std::string(
      "number of arguments in call (" + std::to_string(node->arguments()->size()) +
      ") must match declaration (" + std::to_string(symbol->number_of_arguments()) + ")."
    );
  }

  node->arguments()->accept(this, lvl + 4);

  for (size_t ax = 0; ax < node->arguments()->size(); ax++) {
    auto expected = symbol->argument_type(ax);
    auto given = node->argument(ax)->type();

    if (compareTypes(expected, given, true))
      continue;

    if (expected->name() == cdk::TYPE_TAKUM3 &&
        given->name() == cdk::TYPE_BALANCED3)
      continue;

    throw std::string("type mismatch for argument " + std::to_string(ax + 1) + " of '" + id + "'.");
  }

  node->type(functype->output(0));

  if (node->is_typed(cdk::TYPE_STRUCT)) {
    const std::string return_var_name = "$return_" + id;
    auto return_symbol = p6::make_symbol(false, symbol->qualifier(), node->type(), return_var_name, false, false);

    _symtab.insert(return_var_name, return_symbol);
  }
}

void p6::type_checker::do_function_declaration_node(p6::function_declaration_node *const node, int lvl) {
  const std::string id = fix_function_name(node->identifier());

  auto function = p6::make_symbol(false, node->qualifier(), node->type(), id, false, true, true);

  auto functype = cdk::functional_type::cast(function->type());
  std::vector<std::shared_ptr<cdk::basic_type>> argtypes;
  for (size_t ax = 0; ax < functype->input_length(); ax++)
    argtypes.push_back(functype->input(ax));
  function->set_argument_types(argtypes);

  std::shared_ptr<p6::symbol> previous = _symtab.find(function->name());

  if (previous) {
    if (!previous->isFunction())
      throw std::string("conflicting declaration for '" + function->name() + "'");

    if (previous->qualifier() != function->qualifier())
      throw std::string("conflicting declaration for '" + function->name() + "'");

    if (!compareTypes(previous->type(), function->type(), true))
      throw std::string("conflicting declaration for '" + function->name() + "'");

    return;
  }

  _symtab.insert(function->name(), function);
  _parent->set_new_symbol(function);
}

void p6::type_checker::do_function_definition_node(p6::function_definition_node *const node, int lvl) {
  // TODO: function definition and declaration have duplicate code...
  std::string id = fix_function_name(node->identifier());

  // remember symbol so that args know
  auto function = p6::make_symbol(false, node->qualifier(), node->type(), id, false, true);

  auto oldFunction = _function;
  _function = function;

  std::vector < std::shared_ptr < cdk::basic_type >> argtypes;
  for (size_t ax = 0; ax < node->arguments()->size(); ax++)
    argtypes.push_back(node->argument(ax)->type());
  function->set_argument_types(argtypes);

  std::shared_ptr<p6::symbol> previous = _symtab.find(function->name());
  if (previous) {
    if (previous->forward()) {
      _symtab.replace(function->name(), function);
      _parent->set_new_symbol(function);
    } else {
      throw std::string("conflicting definition for '" + function->name() + "'");
    }
  } else {
    _symtab.insert(function->name(), function);
    _parent->set_new_symbol(function);
  }

  node->arguments()->accept(this, lvl + 2);
  node->block()->accept(this, lvl + 2);

  _function = oldFunction;
}

void p6::type_checker::do_block_node(p6::block_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_address_of_node(p6::address_of_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->lvalue()->accept(this, lvl + 2);
  node->type(cdk::reference_type::create(4, node->lvalue()->type()));
}

void p6::type_checker::do_stack_alloc_node(p6::stack_alloc_node *const node, int lvl) {
  ASSERT_UNSPEC;

  node->argument()->accept(this, lvl + 2);

  if (node->argument()->is_typed(cdk::TYPE_UNSPEC)) {
    node->argument()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
  } else if (!node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    throw std::string("wrong type in argument of unary expression");
  }

  node->type(cdk::reference_type::create(4, cdk::primitive_type::create(0, cdk::TYPE_UNSPEC)));
}

void p6::type_checker::do_sizeof_node(p6::sizeof_node *const node, int lvl) {
  ASSERT_UNSPEC;

  node->expression()->accept(this, lvl + 2);

  if (node->expression()->is_typed(cdk::TYPE_UNSPEC)) {
    throw std::string("unspecified type in sizeof expression");
  }

  node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
}

void p6::type_checker::do_variable_declaration_node(p6::variable_declaration_node *const node, int lvl) {
  auto id = node->identifier();

  if (node->qualifier() == tFORWARD) {
    auto existing = _symtab.find(id);
    if (existing == nullptr) {
      auto sym = p6::make_symbol(false, node->qualifier(), node->type(), id, false, false, true);
      _symtab.insert(id, sym);
      _parent->set_new_symbol(sym);
    } else {
      _parent->set_new_symbol(existing);
    }
    return;
  }

  // Avoid double-registration if this node was already visited in the current scope.
  auto existing = _symtab.find_local(id);
  if (existing != nullptr) {
    _parent->set_new_symbol(existing);
    return;
  }

  if (node->initializer()) {
    node->initializer()->accept(this, lvl + 2);
    if (node->type()->name() == cdk::TYPE_UNSPEC) {
      node->type(node->initializer()->type());
    } else if (node->initializer()->is_typed(cdk::TYPE_UNSPEC)) {
      node->initializer()->type(node->type());
    }
  }

  auto sym = p6::make_symbol(false, node->qualifier(), node->type(), id, node->initializer() != nullptr, false);
  _symtab.insert(id, sym);
  _parent->set_new_symbol(sym);
}

void p6::type_checker::do_null_node(p6::null_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::reference_type::create(4, nullptr));
}

void p6::type_checker::do_index_node(p6::index_node *const node, int lvl) {
  ASSERT_UNSPEC;

  node->base()->accept(this, lvl + 2);
  if (!node->base()->is_typed(cdk::TYPE_POINTER))
    throw std::string("pointer expression expected in index left-value.");

  auto btype = cdk::reference_type::cast(node->base()->type());
  if (btype->referenced() == nullptr)
    throw std::string("cannot index null pointer literal.");
  if (btype->referenced()->name() == cdk::TYPE_FUNCTIONAL)
    throw std::string("cannot index function pointer.");

  node->index()->accept(this, lvl + 2);

  if (node->index()->is_typed(cdk::TYPE_UNSPEC)) {
    node->index()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
  } else if (!node->index()->is_typed(cdk::TYPE_BALANCED3)) {
    throw std::string("integer expression expected in left-value index.");
  }

  node->type(btype->referenced());
}
