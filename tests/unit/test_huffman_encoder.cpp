#include "compressor/huffman.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

TEST_CASE("Frequency counting handles repeated bytes") {
  std::vector<std::uint8_t> input = {'A', 'A', 'A', 'B', 'B'};

  huffman::FrequencyTable expected{};
  expected['A'] = 3;
  expected['B'] = 2;
  huffman::FrequencyTable actual = huffman::count_frequencies(input);

  CHECK(actual == expected);
}

TEST_CASE("Frequency counting handles all bytes values") {
  std::vector<std::uint8_t> input;

  for (std::uint16_t byte = 0; byte < 256; byte++) {
    input.push_back(static_cast<std::uint8_t>(byte));
  }

  huffman::FrequencyTable actual = huffman::count_frequencies(input);

  for (std::uint16_t byte = 0; byte < 256; byte++) {
    CHECK(actual[byte] == 1);
  }
}

TEST_CASE("Frequency counting handles empty input") {
  std::vector<std::uint8_t> input;

  huffman::FrequencyTable expected{};
  huffman::FrequencyTable actual = huffman::count_frequencies(input);

  CHECK(actual == expected);
}

TEST_CASE("Frequency counting repeated single bytes") {
  std::vector<std::uint8_t> input = {'A', 'A', 'A', 'A', 'A'};

  huffman::FrequencyTable expected{};
  expected['A'] = 5;
  huffman::FrequencyTable actual = huffman::count_frequencies(input);

  CHECK(actual == expected);
}

TEST_CASE("Creating leaf nodes with a single symbol") {
  huffman::FrequencyTable freq{};
  freq['A'] = 5;

  auto nodes = huffman::create_leaf_nodes(freq);

  CHECK(nodes.size() == 1);
  CHECK(nodes[0]->frequency == 5);
  CHECK(nodes[0]->symbol == 'A');
  CHECK(nodes[0]->is_leaf() == true);
}

TEST_CASE("Creating leaf nodes with a empty table") {
  huffman::FrequencyTable freq{};

  auto nodes = huffman::create_leaf_nodes(freq);

  CHECK(nodes.empty());
}

TEST_CASE("Creating leaf nodes with multiple symbols") {
  huffman::FrequencyTable freq{};
  freq['A'] = 5;
  freq['B'] = 3;
  freq['C'] = 2;

  auto nodes = huffman::create_leaf_nodes(freq);

  CHECK(nodes.size() == 3);
  CHECK(nodes[0]->frequency == 5);
  CHECK(nodes[0]->symbol == 'A');
  CHECK(nodes[0]->is_leaf() == true);

  CHECK(nodes[1]->frequency == 3);
  CHECK(nodes[1]->symbol == 'B');
  CHECK(nodes[1]->is_leaf() == true);

  CHECK(nodes[2]->frequency == 2);
  CHECK(nodes[2]->symbol == 'C');
  CHECK(nodes[2]->is_leaf() == true);
}

TEST_CASE("Creating leaf nodes that handles boundary values") {
  huffman::FrequencyTable freq{};
  freq[0] = 4;
  freq[255] = 7;

  auto nodes = huffman::create_leaf_nodes(freq);

  CHECK(nodes.size() == 2);
  CHECK(nodes[0]->frequency == 4);
  CHECK(nodes[0]->symbol == '\0');
  CHECK(nodes[0]->is_leaf() == true);

  CHECK(nodes[1]->frequency == 7);
  CHECK(nodes[1]->symbol == 255); // no ascii value for 255
  CHECK(nodes[1]->is_leaf() == true);
}

TEST_CASE("Building tree hanldes single symbol") {
  huffman::FrequencyTable freq{};
  freq['A'] = 5;

  auto root = huffman::build_tree(freq);

  CHECK(root != nullptr);
  CHECK(root->is_leaf());
  CHECK(root->frequency == 5);
  CHECK(root->symbol == 'A');
}

// helper for tree traversal
void traverse(const huffman::HuffmanNode* current_node, std::array<int, 256>& symbol_counts,
              bool& valid_structure) {
  if (current_node != nullptr) {
    if (current_node->is_leaf()) {
      symbol_counts[current_node->symbol]++;
      return;
    } else {
      if (!current_node->left || !current_node->right) {
        valid_structure = false;
      }
    }
    traverse(current_node->left.get(), symbol_counts, valid_structure);
    traverse(current_node->right.get(), symbol_counts, valid_structure);
  }
}

TEST_CASE("Building tree hanldes multiple symbol") {
  huffman::FrequencyTable freq{};
  freq['A'] = 5;
  freq['B'] = 3;
  freq['C'] = 1;
  std::array<int, 256> symbol_counts{};
  bool valid_structure = true;

  auto root = huffman::build_tree(freq);
  traverse(root.get(), symbol_counts, valid_structure);

  CHECK(root != nullptr);
  CHECK_FALSE(root->is_leaf());
  CHECK(root->frequency == 9);
  CHECK(root->left != nullptr);
  CHECK(root->right != nullptr);

  CHECK(symbol_counts['A'] == 1);
  CHECK(symbol_counts['B'] == 1);
  CHECK(symbol_counts['C'] == 1);
  CHECK(symbol_counts['D'] == 0);
  CHECK(valid_structure);
}

TEST_CASE("Building tree hanldes all 256 symbol") {
  huffman::FrequencyTable freq{};
  freq.fill(1);
  std::array<int, 256> symbol_counts{};
  bool valid_structure = true;

  auto root = huffman::build_tree(freq);
  traverse(root.get(), symbol_counts, valid_structure);

  CHECK(root != nullptr);
  CHECK_FALSE(root->is_leaf());
  CHECK(root->frequency == 256);
  CHECK(root->left != nullptr);
  CHECK(root->right != nullptr);

  for (std::size_t index = 0; index < symbol_counts.size(); index++) {
    CHECK(symbol_counts[index] == 1);
  }
  CHECK(valid_structure);
}

TEST_CASE("Building tree handles empty frequency table") {
  huffman::FrequencyTable freq{};

  auto root = huffman::build_tree(freq);

  CHECK(root == nullptr);
}

// helper to find one huffman code is a prefix of another
bool is_prefix(const huffman::HuffmanCode& shorter, const huffman::HuffmanCode& longer) {
  if (shorter.size() > longer.size()) {
    return false;
  }
  return std::equal(shorter.begin(), shorter.end(), longer.begin());
}

TEST_CASE("Generate huffman code for all symbol with non-empty code") {
  std::vector<uint8_t> input{'A', 'A', 'A', 'A', 'A', 'B', 'B', 'B', 'C', 'C'};
  huffman::FrequencyTable freq = huffman::count_frequencies(input);

  auto root = huffman::build_tree(freq);

  huffman::HuffmanCode current_code;
  huffman::CodeTable code_table;

  huffman::generate_code(root.get(), current_code, code_table);

  CHECK_FALSE(code_table['A'].empty());
  CHECK_FALSE(code_table['B'].empty());
  CHECK_FALSE(code_table['C'].empty());

  CHECK_FALSE(is_prefix(code_table['A'], code_table['B']));
  CHECK_FALSE(is_prefix(code_table['B'], code_table['A']));
  CHECK_FALSE(is_prefix(code_table['A'], code_table['C']));
  CHECK_FALSE(is_prefix(code_table['C'], code_table['A']));
  CHECK_FALSE(is_prefix(code_table['B'], code_table['C']));
  CHECK_FALSE(is_prefix(code_table['C'], code_table['B']));
}

TEST_CASE("Generate huffman code for a single symbol") {
  std::vector<uint8_t> input{'A', 'A', 'A', 'A', 'A'};
  huffman::FrequencyTable freq = huffman::count_frequencies(input);

  auto root = huffman::build_tree(freq);

  huffman::HuffmanCode current_code;
  huffman::CodeTable code_table;

  huffman::generate_code(root.get(), current_code, code_table);

  CHECK_FALSE(code_table['A'].empty());
}

TEST_CASE("Huffman encoding handles single input") {
  std::vector<uint8_t> input{'A', 'A', 'A', 'A', 'A'};
  huffman::CodeTable code_table;
  code_table['A'] = {false}; // 0

  auto code = huffman::encode(input, code_table);

  CHECK(code.bytes.size() == 1);
  CHECK(code.bytes[0] == 0);
  CHECK(code.bit_count == 5);
}

TEST_CASE("Huffman encoding packs bits into a complete byte") {
  std::vector<uint8_t> input{'B', 'B', 'B', 'B'};
  huffman::CodeTable code_table;
  code_table['B'] = {true, false}; // 10

  auto code = huffman::encode(input, code_table);

  CHECK(code.bytes.size() == 1);
  CHECK(code.bytes[0] == 0xAA);
  CHECK(code.bit_count == 8);
}

TEST_CASE("Huffman encoding hanldes partial byte padding") {
  std::vector<uint8_t> input{'A', 'B', 'C'};
  huffman::CodeTable code_table;
  code_table['A'] = {false};       // 0
  code_table['B'] = {true, false}; // 10
  code_table['C'] = {true, true};  // 11

  auto code = huffman::encode(input, code_table);

  CHECK(code.bytes.size() == 1);
  CHECK(code.bytes[0] == 0x58);
  CHECK(code.bit_count == 5);
}

TEST_CASE("Huffman encoding handles empty input") {
  std::vector<std::uint8_t> input;
  huffman::CodeTable code_table;

  auto code = huffman::encode(input, code_table);

  CHECK(code.bytes.empty());
  CHECK(code.bit_count == 0);
}

TEST_CASE("Huffman tree serialization hanldes a single leaf") {
  huffman::HuffmanNode node{};
  node.symbol = 'A';
  node.frequency = 1;

  auto serialized = huffman::serialize_tree(&node);

  REQUIRE(serialized.bit_count == 9);
  REQUIRE(serialized.bytes.size() == 2);

  CHECK(serialized.bytes[0] == 0xA0);
  CHECK(serialized.bytes[1] == 0x80);
}

TEST_CASE("Huffman tree serialization handles multiple leafs") {
  huffman::HuffmanNode root{};
  huffman::HuffmanNode left{};
  huffman::HuffmanNode right{};

  left.symbol = 'A';
  left.frequency = 2;

  right.symbol = 'B';
  right.frequency = 3;

  root.frequency = 5;
  root.left = std::make_unique<huffman::HuffmanNode>(std::move(left));
  root.right = std::make_unique<huffman::HuffmanNode>(std::move(right));

  auto serialized = huffman::serialize_tree(&root);

  REQUIRE(serialized.bit_count == 19);
  REQUIRE(serialized.bytes.size() == 3);

  CHECK(serialized.bytes[0] == 0x50);
  CHECK(serialized.bytes[1] == 0x68);
  CHECK(serialized.bytes[2] == 0x40);
}

TEST_CASE("Huffman tree handles empty input") {
  auto serialized = huffman::serialize_tree(nullptr);

  REQUIRE(serialized.bit_count == 0);
  CHECK(serialized.bytes.empty());
}

TEST_CASE("Huffman tree handles boundary symbol value") {
  huffman::HuffmanNode root{};
  huffman::HuffmanNode left{};
  huffman::HuffmanNode right{};

  left.symbol = 0;
  right.symbol = 255;

  root.left = std::make_unique<huffman::HuffmanNode>(std::move(left));
  root.right = std::make_unique<huffman::HuffmanNode>(std::move(right));
  auto serialized = huffman::serialize_tree(&root);

  REQUIRE(serialized.bit_count == 19);

  CHECK(serialized.bytes.size() == 3);
  CHECK(serialized.bytes[0] == 0x40);
  CHECK(serialized.bytes[1] == 0x3F);
  CHECK(serialized.bytes[2] == 0xE0);
}
