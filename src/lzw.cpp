#include "compressor/lzw.hpp"

#include <algorithm>
#include <limits>
#include <vector>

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

// decoder initiliaze
Decoder::Decoder() : dictionary(), next_code(256), previous_code(std::nullopt) {}

// decode a code to its original byte sequence
bool Decoder::decode_sequence(std::uint16_t code, std::vector<std::uint8_t>& sequence) const {
  if (code < 256) {
    sequence.push_back(static_cast<uint8_t>(code));
    return true;
  } else {
    // collete bytes backwards
    while (code >= 256) {
      std::size_t index = code - 256;
      if (index >= dictionary.size()) {
        return false;
      }
      const DictionaryEntry& entry = dictionary[index];
      sequence.push_back(entry.suffix);
      code = entry.prefix;
    }
    // add first byte and restore original order
    sequence.push_back(static_cast<uint8_t>(code));
  }
  std::reverse(sequence.begin(), sequence.end());
  return true;
}

bool Decoder::feed(std::span<const std::uint16_t> input, std::vector<std::uint8_t>& output) {
  for (auto code : input) {
    if (!previous_code.has_value()) {
      std::vector<std::uint8_t> sequence;
      if (!decode_sequence(code, sequence)) {
        return false;
      }
      // append the decoded sequence to output
      output.insert(output.end(), sequence.begin(), sequence.end());
      previous_code = code;
    } else {
      if (code > next_code) {
        return false;
      }
      std::vector<std::uint8_t> sequence;
      // lzw special case
      if (code == next_code) {
        std::vector<std::uint8_t> previous_sequence;
        if (!decode_sequence(*previous_code, previous_sequence)) {
          return false;
        }
        sequence = previous_sequence;
        sequence.push_back(previous_sequence.front());
      } else {
        if (!decode_sequence(code, sequence)) {
          return false;
        }
      }
      DictionaryEntry entry{*previous_code, sequence.front()};
      if (next_code <= std::numeric_limits<std::uint16_t>::max()) {
        dictionary.push_back(entry);
        next_code++;
      }
      output.insert(output.end(), sequence.begin(), sequence.end());
      previous_code = code;
    }
  }
  return true;
}
} // namespace lzw
