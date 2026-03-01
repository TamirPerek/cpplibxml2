# cpplibxml2

**cpplibxml2** is a modern C++23 library providing a safe and convenient wrapper around [libxml2](http://xmlsoft.org/).
It makes it easy to parse, manipulate and serialize XML documents in C++ projects.

## Features

- Fully C++23-compatible
- Lightweight wrappers for libxml2 APIs
- DOM-only API (no SAX/streaming yet)
- Errors returned via `std::expected`
- Cross-platform: Windows, Linux, macOS
- CMake build system for easy integration
- Automated tests and continuous integration

## Scope & Priorities

- **Priority:** Attribute handling and Namespace support
- **DOM scope:** Document/Node creation, traversal, mutation, and serialization
- **Attribute object:** Dedicated `Attribute` type for access and conversion
- **Builder:** `DocBuilder` for creating new documents and transforming existing ones

## Prerequisites

- A C++23-capable compiler
    - GCC ≥ 10
    - Clang ≥ 11
    - MSVC 2019 or newer
- CMake ≥ 3.15

On Debian/Ubuntu, for example:

```bash 
sudo apt-get update sudo apt-get install build-essential cmake
```

## Build & Installation

1. Clone the repository
   ```bash
   git clone https://github.com/TamirPerek/cpplibxml2.git
   cd cpplibxml2
   ```
2. Create and configure the build directory
   ```bash
   mkdir build && cd build
   cmake -DCMAKE_BUILD_TYPE=Release ..
   ```
3. Compile and install
   ```bash
   cmake --build . --config Release
   cmake --install . --prefix /desired/install/path
   ```

## Usage Example

```cpp 
#include <cpplibxml2.hpp> 
#include <print>

int main() {
    auto docRes = cpplibxml2::Doc::parseFile("example.xml");
    if (!docRes) {
        std::println("Failed to parse: {}", docRes.error().what());
        return 1;
    }

    auto rootRes = docRes->root();
    if (!rootRes) {
        std::println("No root node: {}", rootRes.error().what());
        return 1;
    }

    auto nameRes = rootRes->name();
    if (!nameRes) {
        std::println("Failed to read name: {}", nameRes.error().what());
        return 1;
    }

    std::println("Root element: {}", nameRes.value());

    auto xmlRes = docRes->dump();
    if (xmlRes) {
        std::println("{}", xmlRes.value());
    }

    return 0;
}
```

> Note: Class and method names may vary by version. See the `include/` directory for the current API.

## DocBuilder Example

```cpp
#include <cpplibxml2.hpp>
#include <print>

int main() {
    auto builderRes = cpplibxml2::DocBuilder::create("catalog");
    if (!builderRes) {
        std::println("Builder error: {}", builderRes.error().what());
        return 1;
    }
    auto builder = std::move(builderRes.value());

    auto rootRes = builder.root();
    if (!rootRes) {
        std::println("Root error: {}", rootRes.error().what());
        return 1;
    }

    auto setRes = rootRes->setAttribute("id", "42");
    if (!setRes) {
        std::println("Set attribute failed: {}", setRes.error().what());
        return 1;
    }

    auto docRes = builder.build();
    if (!docRes) {
        std::println("Build failed: {}", docRes.error().what());
        return 1;
    }

    auto xmlRes = docRes->dump(true);
    if (xmlRes) {
        std::println("{}", xmlRes.value());
    }

    return 0;
}
```

## Attribute Mutation

```cpp
#include <cpplibxml2.hpp>

void updateAttribute(cpplibxml2::Node &node) {
    auto setRes = node.setAttribute("class", "active");
    if (!setRes) {
        return;
    }

    auto removeRes = node.removeAttribute("obsolete");
    if (!removeRes) {
        return;
    }
}
```

## Running Tests

From the build directory:

```bash 
ctest --output-on-failure
```

## Continuous Integration

This project uses GitHub Actions with a matrix build covering:

- Ubuntu + GCC
- Ubuntu + Clang
- Windows + MSVC

See the workflow file at `.github/workflows/ci.yml`.

[![CMake on multiple platforms](https://github.com/TamirPerek/cpplibxml2/actions/workflows/cmake-multi-platform.yml/badge.svg)](https://github.com/TamirPerek/cpplibxml2/actions/workflows/cmake-multi-platform.yml)

## Contributing

Contributions, bug reports and feature requests are welcome!

1. Open an issue or discuss your idea
2. Clone the repository and create a feature branch
3. Submit a pull request

Please follow the coding style and add tests for new functionality.

## License

This project is licensed under the [MIT License](LICENSE).
