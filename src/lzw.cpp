#include "compressor/lzw.hpp"

#include <cstddef>

namespace lzw {
// calculating hash
std::size_t SequenceKeyHash::operator()(const SequenceKey& sequence) const {
  return (static_cast<std::size_t>(sequence.prefix) << 8) | sequence.suffix;
}

// compares the current object key with the other object
bool SequenceKey::operator==(const SequenceKey& sequence) const {
  return this->prefix == sequence.prefix && this->suffix == sequence.suffix;
}

// encoder constructor
Encoder::Encoder() : encoder_lookup(), next_code(256), current_code(std::nullopt) {}
} // namespace lzw
