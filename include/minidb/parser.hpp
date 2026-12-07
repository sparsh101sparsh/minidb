#pragma once

#include "minidb/table.hpp"

#include <optional>
#include <string_view>
#include <variant>
namespace minidb {

enum class Compare { equal, unequal , less, greater, atMost, atLeast };
struct Filter {
    std::string column;
    Compare op;
    Value value;
};
struct Order {
 std::string column;
  bool descending;
};
struct CreateTable { std::string table; std::vector<Column> columns; };
struct Insert { std::string table; std::vector<Row> rows;};
struct Select {
   std::string table;
   std::vector<std::string> columns;
   std::optional<Filter> filter;
   std::optional<Order> order;
   std::optional<std::size_t> limit;
};
struct CreateDatabase {std::string name; };
struct Use {std::string name; };
struct DropTable { std::string table; };
struct Update { std::string table; std::vector<std::pair<std::string,Value>> changes; std::optional<Filter> filter;};
struct Delete {std::string table; std::optional<Filter> filter;};
struct Describe { std::string table;};
enum class Listing { databases, tables};
struct Show { Listing kind; };
struct Exit {};
using Statement = std::variant<CreateDatabase,Use,CreateTable, DropTable, Insert, Select, Update,Delete, 
   Describe, Show,Exit>;

Statement parse(std::string_view sql);


}
