#include "compressor/lzw.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Decoder reconstructs original input") {
  lzw::Decoder dec;

  std::vector<std::uint16_t> input{65, 66, 256, 65};
  std::vector<std::uint8_t> output;
  std::vector<std::uint8_t> expected_output{'A', 'B', 'A', 'B', 'A'};

  dec.feed(input, output);

  CHECK(output == expected_output);
}

TEST_CASE("Decoder handles repeated characters") {
  lzw::Decoder dec;

  std::vector<std::uint16_t> input{65, 256, 256};
  std::vector<std::uint8_t> output;
  std::vector<std::uint8_t> expected_output{'A', 'A', 'A', 'A', 'A'};

  dec.feed(input, output);

  CHECK(output == expected_output);
}

TEST_CASE("Decoder handles chunked inputs") {
  lzw::Decoder dec;

  std::vector<std::uint16_t> first_chunk{65, 66};
  std::vector<std::uint16_t> second_chunk{256, 65};
  std::vector<std::uint8_t> output;
  std::vector<std::uint8_t> expected_output{'A', 'B', 'A', 'B', 'A'};

  dec.feed(first_chunk, output);
  dec.feed(second_chunk, output);

  CHECK(output == expected_output);
}

TEST_CASE("Decoder rejects invalid dictionary codes") {
  lzw::Decoder dec;

  std::vector<std::uint16_t> input{256};
  std::vector<std::uint8_t> output;

  CHECK(!dec.feed(input, output));
  CHECK(output.empty());
}

TEST_CASE("Decoder rejects future dictionary codes") {
  lzw::Decoder dec;

  std::vector<std::uint16_t> input{65, 257};
  std::vector<std::uint8_t> output;

  CHECK(!dec.feed(input, output));
}

TEST_CASE("Decoder handles failure without leaving corrupted state") {
  lzw::Decoder dec;

  std::vector<std::uint16_t> input{65, 66, 258};
  std::vector<std::uint8_t> output;
  std::vector<std::uint8_t> expected_output{65, 66};

  CHECK(!dec.feed(input, output));
  CHECK(output == expected_output);
}
