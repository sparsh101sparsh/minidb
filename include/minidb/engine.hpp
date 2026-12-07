#pragma once

#include "minidb/parser.hpp"


#include <map>
namespace minidb {
struct Result {
  std::vector<std::string> columns;
  std::vector<Row> rows;
  std::string message;
  std::size_t examined{};
};

class Engine {
public:
  Result execute(const Statement& statement);

private:
  using Tables = std::map<std::string, Table>;
 std::map<std::string,Tables> databases_;
  std::string active_;
  Tables& tables();
  Table& table(const std::string& name);

  Result run(const CreateDatabase& command);
  Result run(const Use& command);
  Result run(const CreateTable& command);
  Result run(const DropTable& command);
 Result run(const Insert& command);
  Result run(const Select& command);
  Result run(const Update& command);
  Result run(const Delete& command);
  Result run(const Describe& command);
  Result run(const Show& command);
  Result run(const Exit&);
};

}
