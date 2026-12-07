#include "minidb/record.hpp"

#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace minidb {


Bytes encodeRow(const Schema& schema, const Row& row){
    const auto prepared = schema.prepare(row);
    Writer writer;
    for(const auto& value : prepared) {
        if (const auto* integer = std::get_if<std::int64_t>(&value)) writer.put(static_cast<std::uint64_t>(*integer));
        else if(const auto* real=std::get_if<double>(&value)){
            static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
            std::uint64_t bits{};
            std::memcpy(&bits,real,sizeof(bits));
            writer.put(bits);
        } else if (const auto* text=std::get_if<std::string>(&value)) writer.text(*text);
        else writer.put<std::uint8_t>(std::get<bool>(value) ? 1 : 0);
    }
    return writer.bytes();
}
Row decodeRow(const Schema& schema,const Bytes& bytes){
  Reader reader(bytes);
  Row row;
  for (const auto& column : schema.columns()){
    switch (column.type){
      case Type::integer: row.emplace_back(signedBits(reader.get<std::uint64_t>())); break;
      case Type::floating: {
        const auto bits =reader.get<std::uint64_t>();
        double real{};
       std::memcpy(&real, &bits,sizeof(real));
        if (!std::isfinite(real)) throw std::runtime_error("invalid FLOAT in record");
        row.emplace_back(real);
        break;
      }
       case Type::text: row.emplace_back(reader.text(bytes.size())); break;
      case Type::boolean: {
       const auto boolean = reader.get<std::uint8_t>();
        if( boolean>1) throw std::runtime_error("invalid BOOLEAN in record");
        row.emplace_back(boolean==1);
        break;
      }
    }
  }
  if (!reader.finished()) throw std::runtime_error("extra bytes at end of record");
  return row;
}

}
