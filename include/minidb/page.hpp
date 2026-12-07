#pragma once

#include "minidb/binary.hpp"
#include <array>
#include <optional>

namespace minidb {


inline constexpr std::size_t pageSize=4096;
inline constexpr std::size_t maxRecordBytes =pageSize-12-4;
using Block =std::array<std::uint8_t,pageSize>;
class Page {
public:
  explicit Page(std::uint32_t id);
 static Page load(Block data, std::uint32_t expectedId);
  std::uint32_t id() const;
  std::uint16_t slots() const;
  std::size_t live() const;
  std::size_t freeBytes() const;
   std::optional<Bytes> read(std::uint16_t slot) const;
  std::optional<std::uint16_t> insert(const Bytes& record);
  bool replace(std::uint16_t slot, const Bytes& record);
  bool erase(std::uint16_t slot);
  const Block& block() const {return data_;}

private:
    struct Slot { std::uint16_t offset; std::uint16_t length;};
    Slot entry(std::uint16_t slot) const;
    void set(std::uint16_t slot, Slot entry);
    std::uint16_t floor() const;
    void compact();
    void pack(std::uint16_t slot,const Bytes& record);

    Block data_{};
};

}
