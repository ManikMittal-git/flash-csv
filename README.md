# flash-csv

An incredibly fast, lightweight, header-only C++20 CSV parser built for user-friendly code and explicit error handling.

## Table of Contents

- [CSV Parser](#csv-parser)
- [Parser API](#parser-api)
- [Error Handling](#error-handling)
- [Performance Benchmark](#performance-benchmark)
- [Integration](#integration)
- [Compiling Tests](#compiling-tests)
- [Platform Support](#platform-support)
- [Contributing](#contributing)
- [License](#license)
- [LLMs](#usage-of-llms)

## CSV Parser

```cpp
#include <iostream>
#include <flashcsv/flashcsv.hpp>

int main() {
  auto file = flashcsv::MappedFile::open("data.csv");
  if (!file) return 1;

  // Optional 2nd argument: custom delimiter (default is ',')
  flashcsv::Parser parser(file.value().view(), ',');

  for (auto row : parser) {
    for (auto field : row) {
      std::cout << field.view() << " ";
    }
    std::cout << "\n";
  }
}
```

Convert fields to numeric types using `field.as<T>()` (returns `Result<T>`):

```cpp
auto price = field.as<double>();
auto quantity = field.as<int>();

if (price && quantity) {
  double notional = price.value() * quantity.value();
}
```

### Escaped Quotes

`Field::view()` strips outer quotes while leaving internal `""` untouched. Call `Field::unescape()` only when you need decoded quotes as a `std::string`:

```cpp
flashcsv::Row row("\"He said \"\"hi\"\"\",second");

auto it = row.begin();  // iterator to first cell

(*it).view();           // He said ""hi"" (std::string_view)
(*it).unescape();       // He said "hi"   (allocates std::string)
```

## Parser API

Public API available in `namespace flashcsv` (all exposed via `#include <flashcsv/flashcsv.hpp>`):

### `MappedFile`

RAII, move-only wrapper around POSIX `mmap`:

```cpp
class MappedFile {
public:
  // Map a file into memory; returns Error::FileNotFound, Error::InvalidFile, or Error::MmapFailed on failure
  [[nodiscard]] static Result<MappedFile> open(const char* path) noexcept;

  // View the mapped bytes
  [[nodiscard]] std::string_view view() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;
  [[nodiscard]] bool empty() const noexcept;
};
```

### `Parser`

Accepts any `std::string_view` (from `MappedFile` or an in-memory buffer), automatically strips a leading UTF-8 BOM (`\xEF\xBB\xBF`), and iterates rows with full RFC 4180 quote and multiline support:

```cpp
class Parser {
public:
  explicit Parser(std::string_view data, char delimiter = ',') noexcept;

  // Underlying buffer view & size
  [[nodiscard]] std::string_view view() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;
  [[nodiscard]] bool empty() const noexcept;

  // Row iteration (handles both \n and \r\n, including embedded newlines in quoted fields)
  [[nodiscard]] RowIterator begin() const noexcept;
  [[nodiscard]] RowIterator end() const noexcept;
};
```

### `Row`

```cpp
class Row {
public:
  explicit Row(std::string_view line, char delimiter = ',') noexcept;

  // Raw row contents (without trailing \r or \n)
  [[nodiscard]] std::string_view view() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;
  [[nodiscard]] bool empty() const noexcept;

  // Field iteration
  [[nodiscard]] FieldIterator begin() const noexcept;
  [[nodiscard]] FieldIterator end() const noexcept;
};
```

### `Field`

```cpp
class Field {
public:
  explicit Field(std::string_view data) noexcept;

  // Content of the cell
  [[nodiscard]] std::string_view view() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;
  [[nodiscard]] bool empty() const noexcept;

  // Numeric parsing (rejects partial parses & overflow)
  template <typename T>
  requires (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>)
  [[nodiscard]] Result<T> as() const noexcept;

  // Allocates a std::string with escaped quotes decoded
  [[nodiscard]] std::string unescape() const;
};
```

## Error Handling

`flash-csv` avoids exceptions on the hot path by returning `Result<T, Error>` (holds either the parsed value or an error code):

```cpp
enum class Error {
  FileNotFound,
  InvalidFile,
  InvalidNumber,
  MmapFailed
};
```

Check `if (res)` or `res.has_value()`, then access `res.value()` or `res.error()`.

## Performance Benchmark

Single-threaded timings measured with a warm OS page cache on two workloads:
- **Structural Scan:** Memory-map the CSV and iterate over every row and field.
- **Numeric Workload:** Parse numeric columns (`double` and `int64_t`) and accumulate `sum(price * qty)`.

### System Details

| Type | Value |
| :--- | :--- |
| Processor | 12th Gen Intel Core i3-1215U |
| Installed RAM | 3.6 GiB (WSL2) |
| OS | Ubuntu on WSL2 (`Linux 6.6.114.1-microsoft-standard-WSL2`) |
| C++ Compiler | `g++ 15.2.0` (`Ubuntu 15.2.0-16ubuntu1`) |

### Results

| Dataset | File Size | Rows | Fields | Structural Scan (1T) | Numeric Workload (1T) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| Synthetic Market Ticks (`ticks_large.csv`) | 127.3 MB | 5,000,000 | 20,000,000 | 0.110 s (~1,155 MB/s) | 0.199 s (~639 MB/s) |
| Real-World Cities (`wcp.csv`) | 123.9 MB | 2,699,354 | 18,895,478 | 0.146 s (~848 MB/s) | — |


In local single-threaded testing across these workloads, `flash-csv` achieved the highest throughput compared to other widely used C++ CSV parsing libraries.

*Note: Benchmark numbers vary significantly depending on CPU architecture, compiler version, dataset characteristics, and I/O conditions. Users are encouraged to independently benchmark `flash-csv` on their own hardware and datasets.*

## Integration

Copy `include/flashcsv/` into your include path and compile with `-std=c++20`, or add it via CMake:

```cmake
add_subdirectory(path/to/flash-csv)
target_link_libraries(your_target PRIVATE flashcsv)
```

## Compiling Tests

```bash
cmake -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Platform Support

- **`Parser`, `Row`, `Field`, `Result`:** Standard C++20 — works on Linux, macOS, and Windows.
- **`MappedFile`:** Uses POSIX `mmap` (Linux and macOS). Windows (`MapViewOfFile`) support is planned.

## Contributing

Contributions, bug reports, and feature requests are welcome. Feel free to open an issue or submit a pull request. Please make sure all existing and new tests pass under `ctest` before submitting.

## License

The project is available under the MIT license.

## Usage of LLMs

1. For memory map knowledge and concepts.
2. For generating tests to check for memory leaks.
3. For benchmarking the library.