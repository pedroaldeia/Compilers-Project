#pragma once

#include <cdk/ast/expression_node.h>

namespace p6
{

  /**
   * Class for describing array/pointer index access nodes.
   */
  class index_node : public cdk::lvalue_node {
    cdk::expression_node *_base;
    cdk::expression_node *_index;

  public:
    index_node(int lineno, cdk::expression_node *base, cdk::expression_node *index) : cdk::lvalue_node(lineno), _base(base), _index(index) {}

    cdk::expression_node *base() { return _base; }
    cdk::expression_node *index() { return _index; }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_index_node(this, level); }
  };

} // p6
