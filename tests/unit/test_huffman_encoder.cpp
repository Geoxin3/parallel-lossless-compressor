#include "compressor/huffman.hpp"

#include <catch2/catch_test_macros.hpp>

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
