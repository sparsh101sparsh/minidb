#include "minidb/value.hpp"
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace minidb {
const char* typeName(Type type) {
    switch(type) {
        case Type::integer: return "INT";
        case Type::floating: return "FLOAT";
        case Type::text: return "TEXT";
        case Type::boolean: return "BOOLEAN";
    }
    throw std::runtime_error("unknown column type");
}

Type typeOf(const Value& value) {
    return static_cast<Type>(value.index() + 1);
}

Value convert(Value value, Type target) {
    if(typeOf(value) == target) {
         if(target == Type::floating && !std::isfinite(std::get<double>(value))){
            throw std::runtime_error("FLOAT must be finite");
        }
         return value;
    }
     if (target == Type::floating && typeOf(value) == Type::integer){
        return static_cast<double>(std::get<std::int64_t>(value));
    }
    throw std::runtime_error(std::string("expected ") + typeName(target) + ", got " +
        typeName(typeOf(value)));
}

std::string display(const Value& value){
    if( const auto* text=std::get_if<std::string>(&value)){
        std::string safe;
        for( unsigned char byte : *text) {
            if (byte == '\n') safe += "\\n";
            else if (byte == '\r') safe += "\\r";
            else if (byte == '\t') safe += "\\t";
            else safe += byte < 32 || byte == 127 ? '?' : static_cast<char>(byte);
        }
        return safe;
    }
    if(const auto* boolean =std::get_if<bool>(&value)) return *boolean ? "true" : "false";
    if (const auto* integer = std::get_if<std::int64_t>(&value)) return std::to_string(*integer);
    std::ostringstream out;
    out << std::setprecision(15) << std::get<double>(value);
    return out.str();
}


}
