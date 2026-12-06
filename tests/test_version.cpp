#include "compressor/version.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string_view>

TEST_CASE("Compressor reports its version", "[version]") {
  REQUIRE(compressor::version() == std::string_view("0.1.0"));
}
