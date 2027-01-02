#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace huffman {
// type alias
using FrequencyTable = std::array<std::uint64_t, 256>;
using HuffmanCode = std::vector<bool>;
using CodeTable = std::array<HuffmanCode, 256>;

FrequencyTable count_frequencies(std::span<const std::uint8_t> input);

// huffman node
struct HuffmanNode {
  std::uint64_t frequency{};
  std::uint8_t symbol{};

  std::unique_ptr<HuffmanNode> left;
  std::unique_ptr<HuffmanNode> right;

  bool is_leaf() const;
};

std::vector<std::unique_ptr<HuffmanNode>> create_leaf_nodes(const FrequencyTable& freq);
std::unique_ptr<HuffmanNode> build_tree(const FrequencyTable& freq);
void generate_code(const HuffmanNode* node, HuffmanCode& current_code, CodeTable& code_table);

struct EncodedData {
  std::vector<std::uint8_t> bytes;
  std::uint64_t bit_count{};
};

EncodedData encode(std::span<const std::uint8_t> input, const CodeTable& code_table);
EncodedData serialize_tree(const HuffmanNode* node);
} // namespace huffman
