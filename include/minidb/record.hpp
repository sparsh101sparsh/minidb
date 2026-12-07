#pragma once


#include "minidb/binary.hpp"
#include "minidb/table.hpp"
#include <tuple>

namespace minidb {

struct RecordId {
   std::uint32_t page;
   std::uint16_t slot;
};
inline bool operator==(RecordId a,RecordId b)  { return a.page==b.page && a.slot==b.slot;}
inline bool operator<(RecordId a , RecordId b)  { return std::tie(a.page, a.slot)<std::tie(b.page , b.slot); }

Bytes encodeRow(const Schema& schema, const Row& row);
Row decodeRow(const Schema& schema, const Bytes& bytes);

}
