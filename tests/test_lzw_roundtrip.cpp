#include "compressor/lzw.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Basic round trip") {
  lzw::Encoder enc;
  lzw::Decoder dec;

  std::vector<std::uint8_t> input = {'A', 'B', 'A', 'B', 'A'};
  std::vector<std::uint16_t> output_encoder;
  std::vector<std::uint8_t> output_decoder;
  std::vector<std::uint8_t> expected = {'A', 'B', 'A', 'B', 'A'};

  enc.feed(input, output_encoder);
  enc.finish(output_encoder);

  CHECK(dec.feed(output_encoder, output_decoder));

  CHECK(output_decoder == expected);
}

TEST_CASE("Empty input round trip") {
  lzw::Encoder enc;
  lzw::Decoder dec;

  std::vector<std::uint8_t> input = {};
  std::vector<std::uint16_t> output_encoder;
  std::vector<std::uint8_t> output_decoder;
  std::vector<std::uint8_t> expected = {};

  enc.feed(input, output_encoder);
  enc.finish(output_encoder);

  CHECK(dec.feed(output_encoder, output_decoder));

  CHECK(output_decoder == expected);
}

TEST_CASE("Single byte round trip") {
  lzw::Encoder enc;
  lzw::Decoder dec;

  std::vector<std::uint8_t> input = {'A'};
  std::vector<std::uint16_t> output_encoder;
  std::vector<std::uint8_t> output_decoder;
  std::vector<std::uint8_t> expected = {'A'};

  enc.feed(input, output_encoder);
  enc.finish(output_encoder);

  CHECK(dec.feed(output_encoder, output_decoder));

  CHECK(output_decoder == expected);
}

TEST_CASE("Repeated byte round trip") {
  lzw::Encoder enc;
  lzw::Decoder dec;

  std::vector<std::uint8_t> input = {'A', 'A', 'A', 'A', 'A', 'A', 'A', 'A'};
  std::vector<std::uint16_t> output_encoder;
  std::vector<std::uint8_t> output_decoder;
  std::vector<std::uint8_t> expected = {'A', 'A', 'A', 'A', 'A', 'A', 'A', 'A'};

  enc.feed(input, output_encoder);
  enc.finish(output_encoder);

  CHECK(dec.feed(output_encoder, output_decoder));

  CHECK(output_decoder == expected);
}

TEST_CASE("Different byte values round trip") {
  lzw::Encoder enc;
  lzw::Decoder dec;

  std::vector<std::uint8_t> input = {0, 1, 2, 127, 128, 200, 254, 255};
  std::vector<std::uint16_t> output_encoder;
  std::vector<std::uint8_t> output_decoder;
  std::vector<std::uint8_t> expected = {0, 1, 2, 127, 128, 200, 254, 255};

  enc.feed(input, output_encoder);
  enc.finish(output_encoder);

  CHECK(dec.feed(output_encoder, output_decoder));

  CHECK(output_decoder == expected);
}

TEST_CASE("Chunked Encoding round trip") {
  lzw::Encoder enc;
  lzw::Decoder dec;

  std::vector<std::uint8_t> input1 = {'A', 'B', 'A'};
  std::vector<std::uint8_t> input2 = {'B', 'A'};
  std::vector<std::uint16_t> output_encoder;
  std::vector<std::uint8_t> output_decoder;
  std::vector<std::uint8_t> expected = {'A', 'B', 'A', 'B', 'A'};

  enc.feed(input1, output_encoder);
  enc.feed(input2, output_encoder);
  enc.finish(output_encoder);

  CHECK(dec.feed(output_encoder, output_decoder));

  CHECK(output_decoder == expected);
}

TEST_CASE("Chunked Decoding round trip") {
  lzw::Encoder enc;
  lzw::Decoder dec;

  std::vector<std::uint8_t> input1 = {'A', 'B', 'A'};
  std::vector<std::uint8_t> input2 = {'B', 'A'};
  std::vector<std::uint16_t> output_encoder;
  std::vector<std::uint8_t> output_decoder;
  std::vector<std::uint8_t> expected = {'A', 'B', 'A', 'B', 'A'};

  enc.feed(input1, output_encoder);
  enc.feed(input2, output_encoder);
  enc.finish(output_encoder);

  std::span<const std::uint16_t> first = std::span<const std::uint16_t>(output_encoder).first(2);
  std::span<const std::uint16_t> second = std::span<const std::uint16_t>(output_encoder).subspan(2);

  CHECK(dec.feed(first, output_decoder));
  CHECK(dec.feed(second, output_decoder));

  CHECK(output_decoder == expected);
}
