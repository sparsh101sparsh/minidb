#include "minidb/table.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <utility>


namespace minidb {


bool validName(const std::string& name){
   const auto start = [](char c) {return (c >= 'a' && c <= 'z') || c == '_';};
   return !name.empty() && name.size() <= 63 && start(name.front()) &&
      std::all_of(name.begin(), name.end(), [&](char c) {return start(c) || (c >= '0' && c <= '9');});
}

Schema::Schema(std::vector<Column> columns) : columns_(std::move(columns)) {
    if (columns_.empty() || columns_.size() > 128) {
        throw std::runtime_error("a table needs 1 to 128 columns");
    }
    std::set<std::string> names;
    for (const auto& column : columns_){
        if (!validName(column.name) || !names.insert(column.name).second) {
            throw std::runtime_error("invalid or duplicate column: " + column.name);
        }
        typeName(column.type);
    }
}

std::size_t Schema::column(const std::string& name) const {
   for (std::size_t i = 0; i < columns_.size(); ++i) {
      if(columns_[i].name == name) return i;
   }
   throw std::runtime_error("unknown column: " + name);
}

Row Schema::prepare(Row row) const {
    if( row.size() != columns_.size()) throw std::runtime_error("row has the wrong number of values");
    for(std::size_t i =  0; i < row.size(); ++i) {
        row[i] =convert(std::move(row[i]), columns_[i].type);
    }
    return row;
}

Table::Table(Schema schema) : schema_(std::move(schema)) {}


void Table::insert(Row row){
    rows_.push_back(schema_.prepare(std::move(row)));
}


void Table::replaceRows(std::vector<Row> rows) {
    for (auto& row : rows) row=schema_.prepare(std::move(row));
    rows_=std::move(rows);
}

}
