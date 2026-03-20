# Trade Data Parser

![C11](https://img.shields.io/badge/C-C11-blue.svg)
![CMake](https://img.shields.io/badge/build-CMake-green.svg)
![License](https://img.shields.io/badge/license-MIT-brightgreen.svg)

High-throughput customs data format parser. Handles CSV, fixed-width, and structured trade message formats. Memory-mapped I/O, zero-copy field access, streaming API for processing files larger than RAM.

## Supported Formats

| Format | Description |
|--------|-------------|
| **CSV** | RFC 4180 compliant with quoted fields, custom delimiters, and streaming callback API |
| **Fixed-width** | Configurable field definitions (name, start position, length, type) |
| **EDIFACT/CUSCAR** | UN/EDIFACT trade message segment parser (UNH, UNT, BGM, LOC, etc.) |

## Performance

- **2 GB/sec** CSV parsing on modern hardware (memory-mapped, zero-copy)
- Streaming API processes files larger than available RAM
- Minimal memory allocations during parsing

## Build

### Prerequisites

- C11 compatible compiler (GCC 4.9+, Clang 3.6+)
- CMake 3.10+ (or GNU Make)

### Using CMake

```bash
mkdir build && cd build
cmake ..
make
```

### Using Make

```bash
make          # Build all targets
make test     # Run tests
make bench    # Run benchmarks
make clean    # Clean build artifacts
```

## Usage

```bash
# Convert CSV to JSON
./trade_parser -i input.csv -f csv -o output.json -t json

# Validate trade data
./trade_parser -i declarations.csv -f csv --validate

# Parse fixed-width format
./trade_parser -i customs.fixed -f fixed -c config/fixed_format.conf -o output.csv -t csv

# Extract specific fields
./trade_parser -i input.csv -f csv --fields hs_code,country_origin,value
```

### Command-Line Options

| Option | Description |
|--------|-------------|
| `-i <file>` | Input file path |
| `-f <format>` | Input format: `csv`, `fixed`, `edifact` |
| `-o <file>` | Output file path (default: stdout) |
| `-t <format>` | Output format: `csv`, `json`, `binary` |
| `-c <file>` | Configuration file for field mappings |
| `--validate` | Validate fields (HS codes, country codes, etc.) |
| `--fields` | Comma-separated list of fields to extract |
| `--delimiter` | CSV delimiter character (default: `,`) |
| `-h` | Show help |

## Configuration

Field mappings are defined in plain-text config files. See `config/csv_format.conf` and `config/fixed_format.conf` for examples.

## Project Structure

```
trade-data-parser/
├── src/
│   ├── main.c              # CLI entry point
│   ├── csv_parser.c/h      # RFC 4180 CSV parser
│   ├── fixed_parser.c/h    # Fixed-width format parser
│   ├── edifact_parser.c/h  # EDIFACT/CUSCAR segment parser
│   ├── field.c/h           # Field value types and conversions
│   ├── mmap_reader.c/h     # Memory-mapped file reader
│   ├── writer.c/h          # Output writer (CSV, JSON, binary)
│   └── validate.c/h        # Field validation (HS codes, ISO, etc.)
├── include/
│   └── common.h            # Shared types, error codes, macros
├── tests/                  # Test suite
├── config/                 # Format configuration files
├── CMakeLists.txt
├── Makefile
└── LICENSE
```

## License

MIT License. See [LICENSE](LICENSE) for details.
