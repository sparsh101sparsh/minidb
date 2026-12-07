#include "minidb/shell.hpp"
#include "minidb/table.hpp"

#include <iostream>
#include <stdexcept>

namespace minidb {
int shell(std::istream& in, std::ostream& out){
    out << "MiniDB typed record demo. Type .demo or .minidb exit.\n";
    for (std::string line; out << "minidb> " << std::flush,std::getline(in, line);){
        if (line == ".minidb exit" || line == "EXIT;") break;
        if (line.empty()) continue;
        if(line != ".demo") {
           out << "Try .demo to show a typed table.\n";
            continue;
        }
        Table table(Schema({{"id", Type::integer} , {"name", Type::text} , {"score",Type::floating},
            {"active", Type::boolean}}));
         table.insert({std::int64_t{1},std::string("Mira"),9.5 , true});
        for (const auto& column : table.schema().columns()) out << column.name << '[' << typeName(column.type) << "]  ";
        out << '\n';
        for (const auto& row : table.rows()){
            for (const auto& item : row) out << display(item) << "  ";
            out << '\n';
        }
    }
    return 0;
}
}
