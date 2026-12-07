#include "minidb/shell.hpp"
#include "minidb/engine.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>


namespace minidb {
namespace {

bool blank(std::string_view text){
    return text.find_first_not_of(" \r\n\t") == std::string_view::npos;
}

std::optional<std::string> nextStatement(std::string& input) {
    bool quoted = false;
     for (std::size_t i=0; i < input.size(); ++i) {
         if (input[i] == '\''){
            if (quoted && i + 1 < input.size() && input[i+1] == '\'') ++i;
            else quoted = !quoted;
        } else if (input[i] == ';' && !quoted) {
            auto sql=input.substr(0,i+1);
            input.erase(0,i+1);
            return sql;
        }
    }
    return {};
}
void show(const Result& result, std::ostream& out) {
    if(!result.columns.empty()) {
        auto widths =  std::vector<std::size_t>(result.columns.size());
        for (std::size_t i =0;i<widths.size();++i) widths[i]= result.columns[i].size();
        for(const auto& row : result.rows){
            for(std::size_t i= 0;i<row.size();++i) widths[i] = std::max(widths[i],display(row[i]).size());
        }
         const auto row = [&](const auto& cell) {
            for(std::size_t i= 0;i<widths.size();++i) {
                if (i) out << " | ";
                 out << std::left << std::setw(static_cast<int>(widths[i])) << cell(i);
           }
            out << '\n';
        };
        row([&](std::size_t i) {return result.columns[i]; });
         for (std::size_t i = 0;i<widths.size();++i){
            if( i) out << "-+-";
            out << std::string(widths[i],'-');
        }
        out << '\n';
        for(const auto& values : result.rows) row([&](std::size_t i){ return display(values[i]); });
    }
    if (!result.message.empty()) out << result.message << '\n';
}

}

int shell(std::istream& in,std::ostream& out){
  out << "MiniDB in-memory SQL. End each statement with a semicolon.\n";
  Engine engine;
  std::string pending;
  const auto handle=[&](const std::string& sql) {
    try {
      const auto statement=parse(sql);
      if (std::holds_alternative<Exit>(statement)) return false;
      show(engine.execute(statement), out);
    } catch(const std::runtime_error& error) {
      out << "Error: " << error.what() << '\n';
    }
    return true;
  };
  for (std::string line; out << (blank(pending) ? "minidb> " : "    -> ") << std::flush,
      std::getline(in,line);){
    if (blank(pending) && line == ".minidb exit") return 0;
    if(blank(pending)) pending.clear();
    pending += line + '\n';
    if (pending.size() > 1024*1024) { out << "Error: statement exceeds 1 MiB\n"; pending.clear(); }
    while (auto statement=nextStatement(pending)){
      if (!handle(*statement)) return 0;
    }
  }
  if(!blank(pending)) handle(pending);
  return 0;
}


}
