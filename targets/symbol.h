#pragma once

#include <string>
#include <memory>
#include <vector>
#include <cdk/types/basic_type.h>

namespace p6
{

  class symbol
  {
    std::string _name;
    bool _constant; // is it a constant?
    int _qualifier;
    std::shared_ptr<cdk::basic_type> _type;
    bool _initialized; // initialized?
    bool _function;    // false for variables
    bool _forward = false;

    std::vector<std::shared_ptr<cdk::basic_type>> _argument_types;
    int _offset = 0;       // 0 means global
    bool _is_main = false; // whether this symbol is the @ relative to the main function

  public:
    symbol(bool constant, int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name, bool initialized,
           bool function, bool forward = false) : _name(name), _constant(constant), _qualifier(qualifier), _type(type), _initialized(initialized), _function(function), _forward(forward)
    {
    }

    virtual ~symbol()
    {
      // EMPTY
    }

    const std::string &name() const
    {
      return _name;
    }
    std::shared_ptr<cdk::basic_type> type() const
    {
      return _type;
    }
    bool is_typed(cdk::typename_type name) const
    {
      return _type->name() == name;
    }
    bool constant() const
    {
      return _constant;
    }

    bool isFunction() const
    {
      return _function;
    }
    int qualifier() const
    {
      return _qualifier;
    }
    int offset() const
    {
      return _offset;
    }
    int offset(int o)
    {
      return _offset = o;
    }
    bool global() const
    {
      return _offset == 0;
    }
    bool is_main() const
    {
      return _is_main;
    }
    bool is_main(bool b)
    {
      return _is_main = b;
    }

    bool argument_is_typed(size_t ax, cdk::typename_type name) const
    {
      return _argument_types[ax]->name() == name;
    }

    // bool isVariable() const {
    //   return !_function;
    // }

    bool forward() const
    {
      return _forward;
    }

    void set_argument_types(const std::vector<std::shared_ptr<cdk::basic_type>> &types)
    {
      _argument_types = types;
    }

    std::shared_ptr<cdk::basic_type> argument_type(size_t ax) const
    {
      return _argument_types[ax];
    }

    size_t argument_size(size_t ax) const
    {
      return _argument_types[ax]->size();
    }

    size_t number_of_arguments() const
    {
      return _argument_types.size();
    }


  };

  inline auto make_symbol(bool constant, int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name,
                          bool initialized, bool function, bool forward = false)
  {
    return std::make_shared<symbol>(constant, qualifier, type, name, initialized, function, forward);
  }

} // p6
