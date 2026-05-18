#pragma once

#include <string>
#include <cdk/ast/typed_node.h>
#include <cdk/ast/sequence_node.h>

namespace p6 {
  //!
  //! Class for describing function declarations.
  //!
  class function_declaration_node: public cdk::typed_node {
    int _qualifier;
    std::string _identifier;

  public:

    function_declaration_node(int lineno, int qualifier, const std::string &identifier, std::shared_ptr<cdk::functional_type> funType) :
        cdk::typed_node(lineno), _qualifier(qualifier), _identifier(identifier) {
      type(funType);
    }

  public:
    int qualifier() {
      return _qualifier;
    }
    const std::string& identifier() const {
      return _identifier;
    }

    void accept(basic_ast_visitor *sp, int level) override {
      sp->do_function_declaration_node(this, level);
    }

  };

} // p6