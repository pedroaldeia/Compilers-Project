#pragma once

#include <cdk/ast/lvalue_node.h>

namespace p6 {

  /**
   * Class for describing read nodes.
   */
  class read_node : public cdk::expression_node {

  public:
    read_node(int lineno) : // aka input
        cdk::expression_node(lineno) {
    }

    void accept(basic_ast_visitor *sp, int level) { sp->do_read_node(this, level); }

  };

} // p6

