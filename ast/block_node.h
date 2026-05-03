#ifndef __TIL_AST_BLOCK_H__
#define __TIL_AST_BLOCK_H__

#include <cdk/ast/basic_node.h>

namespace p6 {

  class block_node : public cdk::basic_node {
    cdk::sequence_node *_declarations, *_instructions;

  public:
    block_node(int lineno, cdk::sequence_node *declarations, cdk::sequence_node *instructions) :
        cdk::basic_node(lineno), _declarations(declarations), _instructions(instructions) {
    }

    bool has_declarations() const { return _declarations != nullptr; }
    bool has_instructions() const { return _instructions != nullptr; }

    cdk::sequence_node *declarations() {
      return _declarations ? _declarations : new cdk::sequence_node(lineno());
    }
    cdk::sequence_node *instructions() {
      return _instructions ? _instructions : new cdk::sequence_node(lineno());
    }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_block_node(this, level); }
  };

} // p6

#endif
