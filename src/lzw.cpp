#include "compressor/lzw.hpp"

#include <limits>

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
// next available code after 256 byte value
Encoder::Encoder() : encoder_lookup(), next_code(256), current_code(std::nullopt) {}

// process input bytes
void Encoder::feed(std::span<const std::uint8_t> input, std::vector<std::uint16_t>& output) {
  for (auto byte : input) {
    if (!current_code.has_value()) {
      current_code = byte;
    } else {
      SequenceKey key{*current_code, byte};
      // checks if the sequence already exists
      auto key_found = encoder_lookup.find(key);
      // adds new sequence if dictionary has space
      if (key_found != encoder_lookup.end()) {
        current_code = key_found->second;
      } else {
        output.push_back(*current_code);
        if (next_code <= std::numeric_limits<std::uint16_t>::max()) {
          encoder_lookup.emplace(key, next_code);
          next_code++;
        }
        current_code = byte;
      }
    }
  }
}

// output the remaining code
void Encoder::finish(std::vector<std::uint16_t>& output) {
  if (current_code.has_value()) {
    output.push_back(*current_code);
  }
  current_code.reset();
}
} // namespace lzw
