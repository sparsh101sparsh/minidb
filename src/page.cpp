#include "minidb/page.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace minidb {
namespace {
constexpr std::uint32_t magic = 0x3147504d; // MPG1, little endian.
constexpr std::uint8_t heapPage=1;
constexpr std::size_t header = 12,slotSize = 4;
constexpr std::size_t address(std::uint16_t slot) { return header+slotSize*slot; }
}


Page::Page(std::uint32_t id) {
  storeLE(data_.data(), magic);
 storeLE(data_.data()+4,id);
  data_[8] =heapPage;
}
Page Page::load(Block data, std::uint32_t expectedId) {
 Page page(expectedId);
  page.data_=std::move(data);
  if (loadLE<std::uint32_t>(page.data_.data())!=magic || page.id()!=expectedId ||
     page.data_[8]!=heapPage || address(page.slots())>pageSize){
    throw std::runtime_error("invalid page header for page " + std::to_string(expectedId));
  }
   std::vector<std::pair<std::size_t, std::size_t>> ranges;
   for(std::uint16_t i = 0;i<page.slots();++i){
    const auto slot = page.entry(i);
    const std::size_t end= std::size_t{slot.offset}+slot.length;
    if ((!slot.length && slot.offset) || (slot.length && (slot.offset<address(page.slots()) || end>pageSize))){
      throw std::runtime_error("invalid slot bounds in page " + std::to_string(expectedId));
   }
    if (slot.length) ranges.emplace_back(slot.offset , end);
  }
  std::sort(ranges.begin(),ranges.end());
  for( std::size_t i=1;i<ranges.size();++i) {
     if (ranges[i-1].second>ranges[i].first) throw std::runtime_error("overlapping page records");
  }

  return page;
}
std::uint32_t Page::id() const { return loadLE<std::uint32_t>(data_.data()+4); }
std::uint16_t Page::slots() const { return loadLE<std::uint16_t>(data_.data()+10); }

Page::Slot Page::entry(std::uint16_t slot) const {
   const auto i=address(slot);
   return {loadLE<std::uint16_t>(data_.data()+i), loadLE<std::uint16_t>(data_.data()+i+2)};
}

void Page::set(std::uint16_t slot, Slot entry){
  const auto i = address(slot);
  storeLE(data_.data()+i,entry.offset);
  storeLE(data_.data()+i+2, entry.length);
}

std::size_t Page::live() const {
    std::size_t count=0;
   for (std::uint16_t i = 0;i<slots();++i) if (entry(i).length) ++count;
    return count;
}

std::size_t Page::freeBytes() const {
  std::size_t size= pageSize-address(slots());
  for (std::uint16_t i=0;i<slots();++i) size-=entry(i).length;
  return size;
}

std::uint16_t Page::floor() const {
   auto offset = static_cast<std::uint16_t>(pageSize);
  for (std::uint16_t i = 0;i<slots();++i) {
     const auto slot= entry(i);
    if (slot.length) offset=std::min(offset,slot.offset);
  }
  return offset;
}

std::optional<Bytes> Page::read(std::uint16_t i) const {
    if (i>=slots()) return {};
    const auto slot=entry(i);
    if(!slot.length) return {};
    return Bytes(data_.begin()+slot.offset,data_.begin()+slot.offset+slot.length);
}

void Page::compact(){
   Page packed(id());
   storeLE(packed.data_.data()+10,slots());
   auto offset= pageSize;
   for( std::uint16_t i =  0;i<slots();++i) {
       const auto slot = entry(i);
      if(!slot.length) continue;
      offset-=slot.length;
      std::copy_n(data_.begin()+slot.offset, slot.length, packed.data_.begin()+static_cast<std::ptrdiff_t>(offset));
      packed.set(i, {static_cast<std::uint16_t>(offset),slot.length});
   }
   data_ = std::move(packed.data_);
}

void Page::pack(std::uint16_t slot, const Bytes& record) {
    if (floor()<address(slots())+record.size()) compact();
    const auto offset=static_cast<std::uint16_t>(floor()-record.size());
    std::copy(record.begin() , record.end(), data_.begin()+offset);
    set(slot, {offset, static_cast<std::uint16_t>(record.size())});
}

std::optional<std::uint16_t> Page::insert(const Bytes& record){
    if(record.empty() || record.size()>maxRecordBytes) throw std::runtime_error("record exceeds page capacity");
    auto slot =  slots();
    for(std::uint16_t i =  0;i<slots();++i) if (!entry(i).length)  { slot=i; break; }
    if (record.size()+(slot==slots() ? slotSize : 0)>freeBytes()) return {};
    if (slot==slots())  {
        // Clear the new slot before looking for the data floor.
        if (floor()<address(static_cast<std::uint16_t>(slot+1))) compact();
        set(slot, {0,0});
       storeLE(data_.data()+10, static_cast<std::uint16_t>(slot+1));
    }
    pack(slot, record);
    return slot;
}


bool Page::replace(std::uint16_t slot, const Bytes& record){
    if(record.empty() || record.size()>maxRecordBytes) throw std::runtime_error("record exceeds page capacity");
    if(slot>=slots()) return false;
    const auto old= entry(slot);
    if(!old.length || record.size()>freeBytes()+old.length) return false;
    erase(slot);
    pack(slot,record);

    return true;
}

bool Page::erase(std::uint16_t slot){
   if (slot>=slots()) return false;
   const auto old = entry(slot);
   if( !old.length) return false;
   std::fill_n(data_.begin()+old.offset, old.length, std::uint8_t{0});
   set(slot, {0, 0});
   return true;
}
}
