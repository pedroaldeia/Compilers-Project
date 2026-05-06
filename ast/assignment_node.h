#pragma once

#include <cdk/ast/expression_node.h>

namespace p6 {

  /**
   * Class for describing assignment nodes.
   */
  class assignment_node : public cdk::expression_node {
    cdk::lvalue_node *_lvalue;
    cdk::expression_node *_rvalue;

  public:
    assignment_node(int lineno, cdk::lvalue_node *lvalue, cdk::expression_node *rvalue) :
        cdk::expression_node(lineno), _lvalue(lvalue), _rvalue(rvalue) {
    }

    cdk::lvalue_node *lvalue() { return _lvalue; }
    cdk::expression_node *rvalue() { return _rvalue; }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_assignment_node(this, level); }
  };

} // p6
