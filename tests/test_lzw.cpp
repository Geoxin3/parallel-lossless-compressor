#include "compressor/lzw.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Encoder starts with an empty lookup") {
  lzw::Encoder encoder;

  REQUIRE(encoder.encoder_lookup.empty());
}

TEST_CASE("SequenceKey equality compares prefix and sufix") {
  const lzw::SequenceKey key1{65, 'B'};
  const lzw::SequenceKey same_key{65, 'B'};
  const lzw::SequenceKey different_suffix{65, 'C'};
  const lzw::SequenceKey different_prefix{66, 'B'};

  CHECK(key1 == same_key);
  CHECK_FALSE(key1 == different_suffix);
  CHECK_FALSE(key1 == different_prefix);
}

TEST_CASE("Equal SequenceKeys produce equal hashes") {
  const lzw::SequenceKey key1{65, 'B'};
  const lzw::SequenceKey key2{65, 'B'};

  const lzw::SequenceKeyHash hasher;

  CHECK(hasher(key1) == hasher(key2));
}

TEST_CASE("Encoder lookup insert and retrieves entries") {
  lzw::EncoderLookup map;
  const lzw::SequenceKey key1{65, 'B'};

  const auto [iterator, inserted] = map.emplace(key1, 256);

  REQUIRE(inserted);
  CHECK(iterator->second == 256);
  CHECK(map.at(key1) == 256);
}

TEST_CASE("Encoder lookup duplicate key") {
  lzw::EncoderLookup map;
  const lzw::SequenceKey key1{65, 'B'};

  const auto [iterator, inserted] = map.emplace(key1, 256);

  REQUIRE(inserted);
  CHECK(iterator->second == 256);
  CHECK(map.at(key1) == 256);

  const auto [iter, ins] = map.emplace(key1, 255);

  CHECK_FALSE(ins);
  CHECK(map.at(key1) == 256);
}

TEST_CASE("Encoder lookup distinguishes different keys") {
  lzw::EncoderLookup map;

  const lzw::SequenceKey key1{65, 'B'};
  const lzw::SequenceKey key2{65, 'C'};

  map.emplace(key1, 256);
  map.emplace(key2, 257);

  CHECK(map.size() == 2);
  CHECK(map.at(key1) == 256);
  CHECK(map.at(key2) == 257);
}

TEST_CASE("Encoder handles continuous input") {
  lzw::Encoder enc;

  std::string input = "ABABA";
  std::vector<std::uint8_t> input_bytes{input.begin(), input.end()};
  std::vector<std::uint16_t> output_bytes;

  enc.feed(input_bytes, output_bytes);
  enc.finish(output_bytes);

  const std::vector<uint16_t> expected{65, 66, 256, 65};

  CHECK(output_bytes == expected);
}

TEST_CASE("Encoder handles chunked input") {
  lzw::Encoder enc;

  std::string input = "AB";
  std::string input2 = "ABA";
  std::vector<std::uint8_t> input_bytes{input.begin(), input.end()};
  std::vector<std::uint8_t> input_bytes2{input2.begin(), input2.end()};
  std::vector<std::uint16_t> output_bytes;

  enc.feed(input_bytes, output_bytes);
  enc.feed(input_bytes2, output_bytes);
  enc.finish(output_bytes);

  const std::vector<uint16_t> expected{65, 66, 256, 65};

  CHECK(output_bytes == expected);
}

TEST_CASE("Encoder preserves sequence across a chunked boundary") {
  lzw::Encoder enc;

  std::string input = "A";
  std::string input2 = "BABA";
  std::vector<std::uint8_t> input_bytes{input.begin(), input.end()};
  std::vector<std::uint8_t> input_bytes2{input2.begin(), input2.end()};
  std::vector<std::uint16_t> output_bytes;

  enc.feed(input_bytes, output_bytes);
  enc.feed(input_bytes2, output_bytes);
  enc.finish(output_bytes);

  const std::vector<uint16_t> expected{65, 66, 256, 65};

  CHECK(output_bytes == expected);
}

TEST_CASE("Encoder handles empty input") {
  lzw::Encoder enc;

  std::vector<std::uint8_t> input_bytes;
  std::vector<std::uint16_t> output_bytes;

  enc.feed(input_bytes, output_bytes);
  enc.finish(output_bytes);

  const std::vector<uint16_t> expected;

  CHECK(output_bytes == expected);
}

TEST_CASE("Encoder handles a single input") {
  lzw::Encoder enc;

  std::string input = "A";
  std::vector<std::uint8_t> input_bytes{input.begin(), input.end()};
  std::vector<std::uint16_t> output_bytes;

  enc.feed(input_bytes, output_bytes);
  enc.finish(output_bytes);

  const std::vector<uint16_t> expected{65};

  CHECK(output_bytes == expected);
}

TEST_CASE("Encoder handles repeated input") {
  lzw::Encoder enc;

  std::string input = "AAAAA";
  std::vector<std::uint8_t> input_bytes{input.begin(), input.end()};
  std::vector<std::uint16_t> output_bytes;

  enc.feed(input_bytes, output_bytes);
  enc.finish(output_bytes);

  const std::vector<uint16_t> expected{65, 256, 256};

  CHECK(output_bytes == expected);
}

TEST_CASE("Encoder fills its dictionary") {
  lzw::Encoder enc;

  std::vector<std::uint8_t> input_bytes;
  std::uint32_t state = 123456789;
  for (std::size_t i = 0; i < 100000; ++i) {
    state = state * 1664525 + 1013904223;
    input_bytes.push_back(static_cast<uint8_t>(state >> 24));
  }
  std::vector<std::uint16_t> output_bytes;

  enc.feed(input_bytes, output_bytes);
  enc.finish(output_bytes);

  const std::size_t output_size_before = output_bytes.size();

  enc.feed(input_bytes, output_bytes);
  enc.finish(output_bytes);

  CHECK(enc.next_code == 65536);
  CHECK(enc.encoder_lookup.size() == 65280);
  CHECK(output_bytes.size() > output_size_before);
}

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
