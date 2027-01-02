#include "compressor/huffman.hpp"

#include <algorithm>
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

// tree construction
std::unique_ptr<HuffmanNode> build_tree(const FrequencyTable& freq) {
  auto heap = create_leaf_nodes(freq);
  if (heap.empty()) {
    return nullptr;
  }
  // comparator
  auto comp = [](const std::unique_ptr<HuffmanNode>& a, const std::unique_ptr<HuffmanNode>& b) {
    if (a->frequency > b->frequency) {
      return true;
    } else if (a->frequency == b->frequency) {
      if (a->symbol > b->symbol) {
        return true;
      } else {
        return false;
      }
    } else {
      return false;
    }
  };
  std::make_heap(heap.begin(), heap.end(), comp);
  // returns minimum node
  auto take_min = [&heap, &comp]() {
    std::pop_heap(heap.begin(), heap.end(), comp);
    auto min = std::move(heap.back());
    heap.pop_back();
    return min;
  };
  // parent construction
  while (heap.size() > 1) {
    auto first = take_min();
    auto second = take_min();
    auto parent = std::make_unique<HuffmanNode>();
    parent->frequency = first->frequency + second->frequency;
    parent->symbol = std::min(first->symbol, second->symbol);
    parent->left = std::move(first);
    parent->right = std::move(second);
    heap.push_back(std::move(parent));
    std::push_heap(heap.begin(), heap.end(), comp);
  }
  return std::move(heap.front());
}

// generate code for huffman nodes
void generate_code(const HuffmanNode* node, HuffmanCode& current_code, CodeTable& code_table) {
  if (node != nullptr) {
    if (node->is_leaf()) {
      // single symbol tree case
      if (current_code.empty()) {
        current_code.push_back(false);
      }
      code_table[node->symbol] = current_code;
      return;
    }
    // left
    current_code.push_back(false);
    generate_code(node->left.get(), current_code, code_table);
    current_code.pop_back();

    // right
    current_code.push_back(true);
    generate_code(node->right.get(), current_code, code_table);
    current_code.pop_back();
  }
}

// encode input symbols using huffman code table
EncodedData encode(std::span<const std::uint8_t> input, const CodeTable& code_table) {
  EncodedData encode_data;
  std::uint8_t current_byte{};
  std::size_t counter{};
  for (std::size_t index = 0; index < input.size(); index++) {
    const auto& code = code_table[input[index]];
    for (bool bit : code) {
      current_byte |= static_cast<std::uint8_t>(static_cast<std::uint8_t>(bit) << (7 - counter));
      ++counter;
      ++encode_data.bit_count;
      if (counter == 8) {
        encode_data.bytes.push_back(current_byte);
        current_byte = 0;
        counter = 0;
      }
    }
  }
  if (counter != 0) {
    encode_data.bytes.push_back(current_byte);
  }
  return encode_data;
}

// (helper) pack  one bit into a byte
void write_bit(EncodedData& serialized_tree, std::uint8_t& current_byte, std::size_t& counter,
               bool bit) {
  current_byte |= static_cast<std::uint8_t>(static_cast<std::uint8_t>(bit) << (7 - counter));
  ++counter;
  ++serialized_tree.bit_count;
  if (counter == 8) {
    serialized_tree.bytes.push_back(current_byte);
    current_byte = 0;
    counter = 0;
  }
}

// (helper) serialize the huffman tree in preorder
void serialize_node(const HuffmanNode* current_node, EncodedData& serialized_tree,
                    std::uint8_t& current_byte, std::size_t& counter) {
  if (current_node == nullptr) {
    return;
  }
  if (current_node->is_leaf()) {
    write_bit(serialized_tree, current_byte, counter, true); // 1
    for (int index = 7; index >= 0; index--) {
      bool bit = (current_node->symbol >> index) & 1;
      write_bit(serialized_tree, current_byte, counter, bit);
    }
  } else {
    write_bit(serialized_tree, current_byte, counter, false); // 0
    serialize_node(current_node->left.get(), serialized_tree, current_byte, counter);
    serialize_node(current_node->right.get(), serialized_tree, current_byte, counter);
  }
}

// serialize the tree and return the packed bits
EncodedData serialize_tree(const HuffmanNode* node) {
  EncodedData serialized_tree{};
  std::uint8_t current_byte{};
  std::size_t counter{};
  serialize_node(node, serialized_tree, current_byte, counter);
  if (counter != 0) {
    serialized_tree.bytes.push_back(current_byte);
  }
  return serialized_tree;
}
} // namespace huffman
