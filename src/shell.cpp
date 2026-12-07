#include "minidb/shell.hpp"
#include "minidb/parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace minidb {
namespace {

bool blank(std::string_view text){
     return text.find_first_not_of(" \r\n\t") == std::string_view::npos;
}

std::optional<std::string> nextStatement(std::string& input) {
  bool quoted=false;
  for (std::size_t i = 0; i < input.size(); ++i){
    if (input[i] == '\'')  {
      if (quoted && i + 1 < input.size() && input[i+1] == '\'') ++i;
      else quoted =  !quoted;
    } else if (input[i] == ';' && !quoted){
      auto sql =input.substr(0, i+1);
     input.erase(0,i+1);
      return sql;
    }
  }

 return {};
}
void showAst(const Statement& statement,std::ostream& out) {
    if(const auto* create=std::get_if<CreateTable>(&statement)) {
        out << "CREATE TABLE " << create->table << " with " << create->columns.size() << " columns\n";
    } else if(const auto* insert =  std::get_if<Insert>(&statement)) {
        out << "INSERT INTO " << insert->table << " with " << insert->rows.size() << " rows\n";
    } else if( const auto* select =  std::get_if<Select>(&statement)){
        out << "SELECT FROM " << select->table << " projecting " << (select->columns.empty() ? "*" : select->columns[0]);
        if( select->filter) out << " with WHERE on " << select->filter->column;
        out << '\n';
     }
}

}

int shell(std::istream& in , std::ostream& out) {
    out << "MiniDB SQL parser. End each statement with a semicolon.\n";
   std::string pending;
   const auto handle =  [&](const std::string& sql) {
      try {
          const auto statement =parse(sql);
         if (std::holds_alternative<Exit>(statement)) return false;
         showAst(statement,out);
      } catch (const std::runtime_error& error) {
         out << "Error: " << error.what() << '\n';
      }
      return true;
   };
   for( std::string line; out << (blank(pending) ? "minidb> " : "    -> ") << std::flush,
          std::getline(in, line);) {
      if (blank(pending) && line == ".minidb exit") return 0;
      if(blank(pending)) pending.clear();
      pending += line + '\n';
      if( pending.size() > 1024*1024) { out << "Error: statement exceeds 1 MiB\n"; pending.clear(); }
      while(auto statement= nextStatement(pending)) {
         if(!handle(*statement)) return 0;
      }
    }
   if(!blank(pending)) handle(pending);
   return 0;
}

}
