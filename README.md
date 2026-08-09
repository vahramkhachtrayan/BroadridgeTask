# Binance Market Data Collection & Aggregation Service

A small C++17 Linux service that connects to the public Binance Spot WebSocket API, receives trade events for configured symbols, aggregates statistics in tumbling time windows, and appends completed windows to an output file.

## Tested Environment

The project was developed and tested with:

- Ubuntu 26.04 (WSL2)
- GCC 15.2.0
- CMake 4.2.3
- Conan 2.31.2
- C++17

## Dependencies

Dependencies are managed using Conan:

- Boost 1.86.0
- OpenSSL 3.4.1
- nlohmann/json 3.11.3
- GoogleTest 1.15.0

## Build

From the repository root:

```bash
conan profile detect --force

conan install . \
    --output-folder=build \
    --build=missing \
    -s build_type=Release

cmake -S . -B build \
    -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build
```

## Run

Run the application by passing the configuration file as the single command-line argument:

```bash
./build/binance_market_data config/config.json
```

Example configuration:

```json
{
    "symbols": [
        "btcusdt",
        "ethusdt",
        "bnbusdt"
    ],
    "window_ms": 10000,
    "flush_interval_ms": 2000,
    "output_file": "market_data.txt"
}
```

## Tests

Tests can be run with:

```bash
cd build
ctest --output-on-failure
```

The tests cover:

- trade exactly on a window boundary
- trades, volume, minimum and maximum aggregation
- window with no trades
- late trade detection
- parsing a Binance trade payload
- parsing a Binance combined stream payload
- malformed JSON
- payloads with missing fields

The aggregation logic does not depend on the network connection and can be tested separately.

## Architecture

The application is split into a few small components:

- `Config` reads the runtime configuration.
- `TradeParser` converts Binance JSON messages into `Trade` objects.
- `Aggregator` assigns trades to windows and calculates trades, volume, minimum price and maximum price.
- `OutputWriter` writes completed windows to the output file.
- `main` creates the WebSocket connection and coordinates the components.

Data flow:

```text
Binance WebSocket
        |
        v
   TradeParser
        |
        v
      Trade
        |
        v
    Aggregator
        |
        v
   OutputWriter
        |
        v
  market_data.txt
```

## Threading Model

The WebSocket receive loop runs synchronously in the main thread.

A second thread periodically checks for completed windows using the configured `flush_interval_ms`.

A mutex protects the aggregator because it is accessed by both threads.

This approach was chosen to keep the implementation simple for the scope of the task.

## Windowing

The Binance exchange timestamp `T` is used to determine the window.

```text
window_start_ms = (T / window_ms) * window_ms
```

Each window represents:

```text
[window_start_ms, window_start_ms + window_ms)
```

Therefore, a trade exactly on a window boundary belongs to the next window.

## Output

Example output:

```text
timestamp=2026-08-09T17:04:10Z
symbol=BNBUSDT trades=181 volume=7868.64928000 min=609.09000000 max=609.30000000
symbol=BTCUSDT trades=21 volume=3848.09850250 min=65222.00000000 max=65222.01000000
symbol=ETHUSDT trades=5 volume=3875.31113000 min=1923.89000000 max=1923.90000000
```

The output file is opened in append mode.

Only symbols that had trades during a window are written.

