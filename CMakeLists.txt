cmake_minimum_required(VERSION 3.25)

project(
  ParallelLosslessCompressor
  VERSION 0.1.0
  LANGUAGES CXX
)

# C++ standard configuration
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Build configuration modules
include(cmake/CompilerWarnings.cmake)
include(cmake/Sanitizers.cmake)

# Core library
add_library(compressor_core STATIC
  src/version.cpp
  src/lzw.cpp
  src/huffman.cpp
)

target_include_directories(compressor_core
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

enable_project_warnings(compressor_core)
enable_project_sanitizers(compressor_core)

# Command-line application
add_executable(compressor
  src/main.cpp
)

target_link_libraries(compressor
  PRIVATE
    compressor_core
)

enable_project_warnings(compressor)
enable_project_sanitizers(compressor)

# Run application
add_custom_target(run
  COMMAND $<TARGET_FILE:compressor>
  DEPENDS compressor
  USES_TERMINAL
)

# Testing
include(CTest)

if(BUILD_TESTING)
  include(FetchContent)

  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
    GIT_SHALLOW TRUE
  )

  FetchContent_MakeAvailable(Catch2)

  add_executable(compressor_tests
    tests/test_version.cpp
    tests/unit/test_lzw_encoder.cpp
    tests/unit/test_lzw_decoder.cpp
    tests/integration/test_lzw_roundtrip.cpp
    tests/unit/test_huffman_encoder.cpp
  )

  target_link_libraries(compressor_tests
    PRIVATE
      compressor_core
      Catch2::Catch2WithMain
  )

  enable_project_warnings(compressor_tests)
  enable_project_sanitizers(compressor_tests)

  include(Catch)
  catch_discover_tests(compressor_tests)
endif()
