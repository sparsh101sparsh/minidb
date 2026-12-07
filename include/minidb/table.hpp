#pragma once
#include "minidb/value.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace minidb {


struct Column {
   std::string name;
   Type type;
};

bool validName(const std::string& name);

class Schema {
public:
    explicit Schema(std::vector<Column> columns);
    const std::vector<Column>& columns() const { return columns_; }
    std::size_t column(const std::string& name) const;
    Row prepare(Row row) const;


private:
  std::vector<Column> columns_;
};

class Table {
public:
  explicit Table(Schema schema);
  const Schema& schema() const { return schema_; }
   const std::vector<Row>& rows() const { return rows_; }
  void insert(Row row);
  void replaceRows(std::vector<Row> rows);

private:
    Schema schema_;
    std::vector<Row> rows_;
};

}
