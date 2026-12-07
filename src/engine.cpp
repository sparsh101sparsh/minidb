#include "minidb/engine.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace minidb {
namespace {

struct BoundFilter {
    std::size_t column;
    Compare op;
    Value value;
};
std::optional<BoundFilter> bindFilter(const Schema& schema, const std::optional<Filter>& filter) {
    if(!filter) return {};
    const auto column= schema.column(filter->column);
    return BoundFilter{column,filter->op, convert(filter->value,schema.columns()[column].type)};
}

bool matches(const Row& row, const std::optional<BoundFilter>& filter){
   if (!filter) return true;
    const auto& value= row[filter->column];
   switch (filter->op){
     case Compare::equal: return value == filter->value;
      case Compare::unequal: return value != filter->value;
      case Compare::less: return value < filter->value;
      case Compare::greater: return value > filter->value;
      case Compare::atMost: return value <= filter->value;
      case Compare::atLeast: return value >= filter->value;
   }
  return false;
}

Result message(std::string text)  {return {{},{}, std::move(text), 0};}

}

Result Engine::execute(const Statement& statement){
   return std::visit([this](const auto& command){ return run(command);} , statement);
}

Engine::Tables& Engine::tables(){
  if (active_.empty()) throw std::runtime_error("choose a database with USE");

  return databases_.at(active_);
}
Table& Engine::table(const std::string& name) {
    auto& list=tables();
    const auto found = list.find(name);
    if(found == list.end()) throw std::runtime_error("unknown table: " + name);
    return found->second;
}


Result Engine::run(const CreateDatabase& command) {
  if (!validName(command.name) || !databases_.try_emplace(command.name).second){
    throw std::runtime_error("invalid or existing database: " + command.name);
  }
  return message("Created database " + command.name);
}
Result Engine::run(const Use& command){
    if (!databases_.count(command.name)) throw std::runtime_error("unknown database: " + command.name);
    active_ = command.name;
    return message("Using " + active_);
}
Result Engine::run(const CreateTable& command) {
    if(!validName(command.table)) throw std::runtime_error("invalid table name");
    if (!tables().try_emplace(command.table, Schema(command.columns)).second) {
        throw std::runtime_error("table already exists: " + command.table);
    }
    return message("Created table " + command.table);
}

Result Engine::run(const DropTable& command){
     if (!tables().erase(command.table)) throw std::runtime_error("unknown table: " + command.table);
    return message("Dropped table " + command.table);
}

Result Engine::run(const Insert& command) {
  auto& target = table(command.table);
   auto prepared= command.rows;
  for(auto& row : prepared) row=target.schema().prepare(std::move(row));
   for (auto& row : prepared) target.insert(std::move(row));

  return message(std::to_string(prepared.size()) + " inserted");
}

Result Engine::run(const Select& command)  {
    const auto& source=table(command.table);
    const auto& schema = source.schema();
    const auto filter =bindFilter(schema, command.filter);
    Result result;
    std::vector<std::size_t> projection;
     if(command.columns.empty()) {
        for (const auto& column : schema.columns()) { projection.push_back(projection.size()); result.columns.push_back(column.name); }
    } else {
        for(const auto& column : command.columns){ projection.push_back(schema.column(column)); result.columns.push_back(column); }
    }
    std::vector<const Row*> matched;
    for(const auto& row : source.rows()) {
        ++result.examined;
         if (matches(row, filter)) matched.push_back(&row);
    }
    if(command.order) {
        const auto order = schema.column(command.order->column);
         std::stable_sort(matched.begin(), matched.end(), [&](const Row* a, const Row* b)  {

            return command.order->descending ? (*b)[order] < (*a)[order] : (*a)[order] < (*b)[order];
        });
    }
    for (const auto* row : matched){
        if (command.limit && result.rows.size() >= *command.limit) break;
        Row selected;
        for (const auto column : projection) selected.push_back((*row)[column]);
        result.rows.push_back(std::move(selected));
    }
    result.message = std::to_string(result.rows.size()) + " rows | " + std::to_string(result.examined) + " examined";
    return result;
}

Result Engine::run(const Update& command){
  auto& target= table(command.table);
  const auto& schema =target.schema();
  const auto filter= bindFilter(schema, command.filter);
  std::map<std::size_t,Value> changes;
  for (const auto& [name, value] : command.changes)  {
    const auto index=schema.column(name);
    if( !changes.emplace(index, convert(value,schema.columns()[index].type)).second) {
      throw std::runtime_error("duplicate assignment: " + name);
    }
  }
  auto rows =target.rows();
  std::size_t changed =0;
  for (auto& row : rows){
    if (!matches(row, filter)) continue;
    for(const auto& [index,value] : changes) row[index] = value;
    ++changed;
  }
   target.replaceRows(std::move(rows));
  return message(std::to_string(changed) + " updated");
}


Result Engine::run(const Delete& command){
  auto& target = table(command.table);
  const auto filter = bindFilter(target.schema(), command.filter);
  std::vector<Row> keep;
  for( const auto& row : target.rows()) if(!matches(row,filter)) keep.push_back(row);
  const auto removed = target.rows().size() - keep.size();
  target.replaceRows(std::move(keep));
  return message(std::to_string(removed) + " deleted");
}

Result Engine::run(const Describe& command){
  Result result{{"column", "type"},{}, {}, 0};
   for(const auto& column : table(command.table).schema().columns()) {
    result.rows.push_back({column.name, std::string(typeName(column.type))});
   }
  return result;
}
Result Engine::run(const Show& command)  {
   Result result{{command.kind==Listing::databases ? "database" : "table"}, {}, {},0};
   if (command.kind==Listing::databases){
      for(const auto& [name, tables] : databases_) result.rows.push_back({name});
   } else {
     for(const auto& [name , table] : tables()) result.rows.push_back({name});
   }

   return result;
}

Result Engine::run(const Exit&) { return {}; }

}
