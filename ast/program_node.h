#pragma once

#include <cdk/ast/basic_node.h>
#include "ast/function_definition_node.h"
#include "p6_parser.tab.h"

namespace p6 {

  /**
   * Class for describing program nodes (main function).
   */
  class program_node : public function_definition_node {
  public:
    program_node(int lineno, p6::block_node *body) :
        function_definition_node(lineno, tPUBLIC, cdk::primitive_type::create(4, cdk::TYPE_INT), 
                                  "", new cdk::sequence_node(lineno), body) {
    }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_program_node(this, level); }
  };

} // p6

