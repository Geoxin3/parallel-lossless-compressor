#include "compressor/huffman.hpp"

#include <utility>

namespace huffman {
// count frequency
FrequencyTable count_frequencies(std::span<const std::uint8_t> input) {
  // initializes all elements to 0
  FrequencyTable frequency{};
  for (auto bytes : input) {
    frequency[bytes]++;
  }
  return frequency;
}

// true when both unique_ptrs are empty
bool HuffmanNode::is_leaf() const {
  return !left && !right;
}

// create leaf nodes for symbols with non zero frequency
std::vector<std::unique_ptr<HuffmanNode>> create_leaf_nodes(const FrequencyTable& freq) {
  std::vector<std::unique_ptr<HuffmanNode>> vec;
  for (std::size_t index = 0; index < freq.size(); index++) {
    if (freq[index] == 0) {
      continue;
    }
    auto node = std::make_unique<HuffmanNode>();
    node->frequency = freq[index];
    node->symbol = static_cast<std::uint8_t>(index);
    vec.push_back(std::move(node));
  }
  return vec;
}
} // namespace huffman
