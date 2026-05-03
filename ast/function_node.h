#ifndef __TIL_AST_FUNCTION_H__
#define __TIL_AST_FUNCTION_H__

#include <string>
#include <cdk/ast/sequence_node.h>
#include <cdk/ast/expression_node.h>
#include "ast/block_node.h"

namespace p6 {

  //! Class for describing functions.
  class function_node : public cdk::expression_node {
    cdk::expression_node *_name;
    cdk::sequence_node *_arguments;
    p6::block_node *_body;

  public:
    function_node(int lineno, cdk::expression_node *name, std::shared_ptr<cdk::basic_type> ret_type, cdk::sequence_node *arguments,
                  p6::block_node *body) :
        cdk::expression_node(lineno), _name(name), _arguments(arguments), _body(body) {
      std::vector<std::shared_ptr<cdk::basic_type>> inputs;
      
      for (size_t i = 0; i < _arguments->size(); i++)
        inputs.push_back(dynamic_cast<cdk::typed_node *>(_arguments->node(i))->type());
      type(cdk::functional_type::create(inputs, ret_type));
    }

    cdk::expression_node *name() { return _name; }
    cdk::sequence_node *arguments() { return _arguments; }
    cdk::typed_node *argument(size_t ax) {
      return dynamic_cast<cdk::typed_node *>(_arguments->node(ax));
    }
    p6::block_node *body() { return _body; }

    void accept(basic_ast_visitor *sp, int level) override { sp->do_function_node(this, level); }
  };

} // p6

#endif
