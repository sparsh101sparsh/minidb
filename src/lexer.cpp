#include "minidb/lexer.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>


namespace minidb {
namespace {

bool digit(char c) { return c >= '0' && c <= '9'; }
bool alpha(char c) {
   return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

std::runtime_error invalid(std::size_t offset, const std::string& message){
   return std::runtime_error("SQL byte " + std::to_string(offset + 1) + ": " + message);
}

constexpr std::string_view keywords[] = {
   "CREATE" , "TABLE", "DATABASE","DROP" , "USE","INSERT", "INTO", "VALUES","SELECT","FROM", "WHERE", "UPDATE",
   "SET", "DELETE","ORDER","BY", "ASC","DESC", "LIMIT","SHOW", "DATABASES", "TABLES", "DESCRIBE",
   "INT", "FLOAT", "TEXT", "BOOLEAN","TRUE", "FALSE", "EXIT","INDEX","INDEXES", "ON", "EXPLAIN", 
   "BEGIN", "COMMIT", "ROLLBACK",
};

}


std::vector<Token> lex(std::string_view input) {
    std::vector<Token> result;
    for (std::size_t i=0; i < input.size();) {
        const auto start = i;
        const char c =  input[i++];
        if(std::isspace(static_cast<unsigned char>(c))) continue;


        if(alpha(c)) {
            while (i < input.size() && (alpha(input[i]) || digit(input[i]))) ++i;
            std::string lower(input.substr(start, i-start)),upper = lower;
             for (auto& ch : lower) if(ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            for (auto& ch : upper) if(ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
            const bool keyword=std::find(std::begin(keywords), std::end(keywords),upper) != std::end(keywords);
            result.push_back({keyword ? TokenKind::keyword : TokenKind::identifier, keyword ? upper : lower, start});
        } else if (digit(c) || ((c == '-' || c == '+') && i < input.size() && digit(input[i]))){
            while(i < input.size() && digit(input[i])) ++i;
            if (i < input.size() && input[i] == '.') {
                ++i;
                 while (i < input.size() && digit(input[i])) ++i;
            }
            if (i < input.size() && (input[i] == 'e' || input[i] == 'E')) {
                ++i;
                if( i < input.size() && (input[i] == '+' || input[i] == '-')) ++i;
                if(i == input.size() || !digit(input[i])) throw invalid(i,"expected an exponent digit");
                while(i < input.size() && digit(input[i])) ++i;
            }
            result.push_back({TokenKind::number, std::string(input.substr(start, i-start)),start});
        } else if( c == '\'') {
             std::string value;
            bool closed = false;
            while(i < input.size()) {
                if (input[i] != '\''){ value += input[i++]; continue; }
                ++i;
                if (i < input.size() && input[i] == '\'') { value += input[i++]; continue; }
                closed=true;
                break;
            }
            if(!closed) throw invalid(start, "unterminated string");
            result.push_back({TokenKind::string,std::move(value), start});
        } else if (c == '=' || c == '!' || c == '<' || c == '>'){
            if (i < input.size() && input[i] == '=' && c != '=') ++i;
             else if (c == '!') throw invalid(start, "expected !=");
            else if (c == '<' && i < input.size() && input[i] == '>') ++i;
            result.push_back({TokenKind::comparison,std::string(input.substr(start,i-start)), start});
        } else if(std::string_view("(),;*").find(c) != std::string_view::npos) {
            result.push_back({TokenKind::punctuation,std::string(1, c), start});
        } else {
            throw invalid(start, "unexpected character");
        }
    }
    result.push_back({TokenKind::end, "",input.size()});
    return result;
}

}
