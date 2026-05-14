# Gemini OrderBook

A C++23 application that connects to the Gemini WebSocket L2 market-data feed for BTCUSD and continuously prints the best bid and ask price/quantity whenever either changes:

```
80252.03 0.01960000 - 80255.89 0.01381008
80254.03 0.02610000 - 80255.89 0.03341008
```

Format: `<bid_price> <bid_qty> - <ask_price> <ask_qty>`

Example output
![Output](assets/output.png)

---

## Prerequisites

### System tools

| Tool                | Purpose | Install |
|---------------------|---------|---------|
| **clang / clang++** | C++23 compiler (required — build scripts pass `-stdlib=libc++`) | `brew install llvm` then ensure `clang` is on `PATH` |
| **CMake $\ge$ 4.2** | Build system | `brew install cmake` |
| **Ninja**           | Build backend | `brew install ninja` |
| **uv**              | Python package/venv manager used to install Conan | `brew install uv` or `curl -LsSf https://astral.sh/uv/install.sh \| sh` |


### Python / Conan (managed via uv)

Conan 2 is declared as a Python dependency in `pyproject.toml` and installed into a local `.venv` by `uv`. You do **not** need a global `pip install conan`.

```bash
uv sync          # creates .venv and installs conan into it
```

After `uv sync`, initialise a Conan profile if you have not done so before:

```bash
.venv/bin/conan profile detect --force
```

> The `make` targets and `build.sh` both prepend `.venv/bin` to `PATH` automatically, so `conan` is available without manual activation.

## Quick Start

```bash
# 1. Bootstrap the Python venv (installs Conan)
uv sync

# 2. Initialise Conan profile (first time only)
.venv/bin/conan profile detect --force

# 3. Build (debug) and run
make run
```

Press **Ctrl-C** to stop.

## Make Targets

```
make build          Configure (runs Conan automatically) + build — debug
make release        Configure + build — release
make run            Build debug, then launch ./build/debug/ob
make test           Build debug, then run all GoogleTests via ctest
make test-filter    Run tests matching a regex: make test-filter FILTER=OrderBook
make fmt            Run clang-format in-place on all source files
make clean          rm -rf build
make distclean      rm -rf build .venv
```

## build.sh

`build.sh` is a self-contained alternative to Make. It activates `.venv` itself.

```bash
./build.sh all              # configure + build (debug)
./build.sh run              # build + run main executable
./build.sh test             # build + run all tests
./build.sh test <name>      # run a single test binary by name
./build.sh format           # clang-format all sources
./build.sh check_deps       # include-what-you-use analysis (requires iwyu)
./build.sh clean            # remove build directory
./build.sh --release all    # same as above but Release build
```

## Project Structure

```
├── include/
│   ├── orderbook.hpp          # OrderBook + PriceLevel types
│   ├── websocket_session.hpp  # RAII WebSocket/TLS session
│   └── gemini_connector.hpp   # Connector + process_l2_message declaration
├── src/
│   ├── orderbook.cpp
│   ├── websocket_session.cpp
│   └── gemini_connector.cpp
├── tests/
│   └── test.cpp               # GoogleTest suite
├── main.cpp                   # Entry point
├── conanfile.py               # Conan 2 dependency manifest
├── pyproject.toml             # uv project (conan as Python dep)
├── CMakeLists.txt
├── CMakeUserPresets.json
├── Makefile
└── build.sh
```

## Dependencies (managed by Conan 2)

| Library | Version | Role |
|---------|---------|------|
| Boost | 1.84.0 | Boost.Beast (WebSocket), Boost.Asio (async I/O) |
| OpenSSL | 3.6.0 | TLS layer for the WebSocket connection |
| nlohmann/json | 3.12.0 | JSON parsing of Gemini L2 messages |
| spdlog | 1.16.0 | Logging (BBO output + error messages) |
| GoogleTest | 1.17.0 | Unit test framework |

All dependencies are fetched and built by Conan during the first CMake configure step, no manual installation needed beyond the prerequisites listed above.