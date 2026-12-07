#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace minidb {


enum class TokenKind { keyword, identifier, number, string, comparison, punctuation,end };
struct Token {
   TokenKind kind;
    std::string text;
   std::size_t offset;
};

std::vector<Token> lex(std::string_view input);
}
