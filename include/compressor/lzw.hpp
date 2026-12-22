#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace lzw {
// dictionary
struct DictionaryEntry {
  std::uint16_t prefix;
  std::uint8_t suffix;
};

// lookup
struct SequenceKey {
  std::uint16_t prefix;
  std::uint8_t suffix;

  bool operator==(const SequenceKey& sequence) const;
};

// hash
struct SequenceKeyHash {
  std::size_t operator()(const SequenceKey& sequence) const;
};

// type alias
using Dictionary = std::vector<DictionaryEntry>;
using EncoderLookup = std::unordered_map<SequenceKey, std::uint16_t, SequenceKeyHash>;

// encoder
struct Encoder {
  EncoderLookup encoder_lookup;
  std::uint32_t next_code;
  std::optional<std::uint16_t> current_code;

  Encoder();
  void feed(std::span<const std::uint8_t> input, std::vector<std::uint16_t>& output);
  void finish(std::vector<std::uint16_t>& output);
};

// decoder
struct Decoder {
  Dictionary dictionary;
  std::uint32_t next_code;
  std::optional<std::uint16_t> previous_code;

  Decoder();
  bool feed(std::span<const std::uint16_t> input, std::vector<std::uint8_t>& output);

private:
  bool decode_sequence(std::uint16_t code, std::vector<std::uint8_t>& sequence) const;
};
} // namespace lzw
