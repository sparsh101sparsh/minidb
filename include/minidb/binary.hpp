#pragma once


#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace minidb {


using Bytes = std::vector<std::uint8_t>;

template<class Integer>
Integer loadLE(const std::uint8_t* first){
   std::uint64_t value=0;
   for (std::size_t i=0;i<sizeof(Integer);++i) value |= std::uint64_t{first[i]} << (8*i);

   return static_cast<Integer>(value);
}

template<class Integer>
void storeLE(std::uint8_t* first, Integer value){
    for (std::size_t i=0;i<sizeof(Integer);++i) first[i]=static_cast<std::uint8_t>(value >> (8*i));
}

class Writer {
public:
    template<class Integer> void put(Integer value){
        const auto start = bytes_.size();
        bytes_.resize(start+sizeof(Integer));
        storeLE(bytes_.data()+start, value);
    }

    void text(const std::string& text);
    const Bytes& bytes() const {return bytes_; }

private:
   Bytes bytes_;
};

class Reader {
public:
  explicit Reader(const Bytes& bytes) : bytes_(bytes) {}
   Reader(Bytes&&) =delete;
  template<class Integer> Integer get() {
    need(sizeof(Integer));
    const auto value = loadLE<Integer>(bytes_.data()+offset_);
    offset_+=sizeof(Integer);
    return value;
  }

  std::string text(std::size_t maximum);
  bool finished() const { return offset_==bytes_.size(); }

private:
  void need(std::size_t size) const;
 const Bytes& bytes_;
  std::size_t offset_{};
};

std::int64_t signedBits(std::uint64_t bits);


}
