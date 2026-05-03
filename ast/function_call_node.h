#pragma once

#include <cdk/ast/expression_node.h>

namespace p6 {

  /**
   * Class for describing function nodes.
   */
  class function_call_node : public cdk::expression_node {
    cdk::expression_node *_function;
    cdk::sequence_node *_arguments;
    std::shared_ptr<p6::symbol> _symbol;

  public:
    // function call with no arguments
    function_call_node(int lineno, cdk::expression_node *function) :
        cdk::expression_node(lineno), _function(function), _arguments(new cdk::sequence_node(lineno)) {
    }
    // function call with arguments
    function_call_node(int lineno, cdk::expression_node *function, cdk::sequence_node *arguments) :
        cdk::expression_node(lineno), _function(function), _arguments(arguments) {
    }

    cdk::expression_node *function() { return _function; }

    cdk::sequence_node *arguments() { return _arguments; }

    cdk::expression_node *argument(size_t ix) {
      return dynamic_cast<cdk::expression_node *>(_arguments->node(ix));
    }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_function_call_node(this, level); }

  };

} // p6