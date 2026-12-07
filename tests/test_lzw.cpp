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
