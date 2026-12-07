#include "minidb/binary.hpp"

#include <limits>
#include <stdexcept>

namespace minidb {

void Writer::text(const std::string& text){
    if (text.size()>std::numeric_limits<std::uint32_t>::max()) throw std::runtime_error("text is too large");
    put(static_cast<std::uint32_t>(text.size()));
    bytes_.insert(bytes_.end(),text.begin(), text.end());
}
void Reader::need(std::size_t size) const {
    if(size>bytes_.size()-offset_) throw std::runtime_error("truncated binary data");
}
std::string Reader::text(std::size_t maximum) {
  const auto length= get<std::uint32_t>();
  if (length>maximum) throw std::runtime_error("invalid binary text length");
  need(length);
  const auto start = bytes_.begin()+static_cast<std::ptrdiff_t>(offset_);
  offset_+=length;
  return {start, start+length};
}

std::int64_t signedBits(std::uint64_t bits) {
   if (bits<=static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) return static_cast<std::int64_t>(bits);
   return -1-static_cast<std::int64_t>(std::numeric_limits<std::uint64_t>::max()-bits);
}

}
