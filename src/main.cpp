#include "compressor/version.hpp"

#include <iostream>

int main() {
  std::cout << "Parallel Lossless Compressor v" << compressor::version() << "\n";

  return 0;
}
