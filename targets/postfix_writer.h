#pragma once

#include "targets/basic_ast_visitor.h"

#include <sstream>
#include <stack>
#include <set>
#include <optional>
#include <vector>
#include <cdk/emitters/basic_postfix_emitter.h>

namespace p6 {

  //!
  //! Traverse syntax tree and generate the corresponding assembly code.
  //!
  class postfix_writer: public basic_ast_visitor {
    enum class Context { Args, Body, Global };
    std::stack<Context> _context;
    
    cdk::symbol_table<p6::symbol> &_symtab;

    std::set<std::string> _functions_to_declare;

    // semantic analysis
    bool _errors, _inFunction, _inFunctionName, _inFunctionArgs, _inFunctionBody;
    bool _inForInit;
    bool _returnSeen; // when building a function
    std::vector<int> _forIni, _forStep, _forEnd; // for break/repeat
    std::stack<bool> _globals; // for deciding whether a variable is global or not
    std::shared_ptr<p6::symbol> _function; // for keeping track of the current function and its arguments
    int _offset; // current framepointer offset (0 means no vars defined)
    cdk::typename_type _lvalueType;

    // remember function name for resolving '@'
    std::string _currentFunctionName;
    std::string _currentBodyRetLabel; // where to jump when a return occurs of an exclusive section ends
    std::stack<std::shared_ptr<p6::symbol>> _functions; // for keeping track of the current function and its arguments

    bool _forceOutsideFunction = false; // whether to force future declarations to be global
    std::stack<std::string> _functionLabels; // (history of) label of current visiting function

    cdk::basic_postfix_emitter &_pf;

    std::optional<std::string> _externalFunctionName; // name of external function to be called, if any
    std::set<std::string> _externalFunctionsToDeclare; // set of external functions to declare

    bool _visitedFinalInstruction = false; // whether a final instruction was visited; no others should follow in this block
    int _lbl;

  public:
    postfix_writer(std::shared_ptr<cdk::compiler> compiler, cdk::symbol_table<p6::symbol> &symtab, cdk::basic_postfix_emitter &pf) :
        basic_ast_visitor(compiler), _symtab(symtab), _errors(false), _inFunction(false), _inFunctionName(false), _inFunctionArgs(
            false), _inFunctionBody(false), _inForInit(false), _returnSeen(false), _function(nullptr), _offset(0), _lvalueType(
            cdk::TYPE_VOID), _currentFunctionName(""), _currentBodyRetLabel(""), _pf(pf), _lbl(0) {
      _context.push(Context::Global);
    }

  public:
    ~postfix_writer() {
      os().flush();
    }

  private:
    /** Method used to generate sequential labels. */
    inline std::string mklbl(int lbl) {
      std::ostringstream oss;
      if (lbl < 0)
        oss << ".L" << -lbl;
      else
        oss << "_L" << lbl;
      return oss.str();
    }

    inline bool inFunction() {
      return !_forceOutsideFunction && !_functionLabels.empty();
    }

    void error(int lineno, std::string s) {
      std::cerr << "error: " << lineno << ": " << s << std::endl;
    }

  public:
  // do not edit these lines
#define __IN_VISITOR_HEADER__
#include ".auto/visitor_decls.h"       // automatically generated
#undef __IN_VISITOR_HEADER__
  // do not edit these lines: end

  };

} // p6
