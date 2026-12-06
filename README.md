# Parallel Lossless Compressor

A cross-platform, parallel, two-stage lossless data compression system
written in C++20.

## Project Status

Currently under development.

## Requirements

- C++20 compiler
- CMake 3.25+
- Ninja
- Git

## Build and Development

Clone the repository and enter its directory.

Configure and build:

```bash
./dev configure
./dev build
```

Run tests:

```bash
./dev test
```

Run the application:

```bash
./dev run
```

Build and test with AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
./dev sanitize
```

Build the release configuration:

```bash
./dev release
```

## Architecture

The project is being developed with a modular architecture:

- Compression engine
- File format and I/O
- Parallel execution
- Benchmarking
- Command-line application
- Desktop GUI

## License

To be decided.
