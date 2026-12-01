#pragma once

#include "syntax.hpp"

#include <iosfwd>
#include <variant>

struct Value {
    using Array = std::vector<Value>;
    std::variant<std::string, Array> data;
};

Value evaluate(const Document& document);
void writeJson(std::ostream& output, const Value& value);
