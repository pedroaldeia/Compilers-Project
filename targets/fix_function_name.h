#include <string>

static std::string fix_function_name(const std::string &name) {
    if (name == "p6")
    return "_main";
    if (name == "_main")
    return "._main";
    return name;
}