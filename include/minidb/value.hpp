#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace minidb {

enum class Type : std::uint8_t { integer = 1, floating , text, boolean};
using Value = std::variant<std::int64_t,double,std::string,bool>;
using Row = std::vector<Value>;

const char* typeName(Type type);
Type typeOf(const Value& value);
Value convert(Value value,Type target);
std::string display(const Value& value);
}
