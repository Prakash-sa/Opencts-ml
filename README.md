# OpenCTS-ML

A hardened C++17 command-line tool for analyzing clock-tree Elmore delays. The codebase now includes a reusable core library, configurable CLI, concurrent post-processing, and regression tests so it can be integrated into larger CTS/ML workflows.

## Features
- Robust parser for a human-friendly clock tree description format
- Reusable `opencts_core` library with Elmore solver, stats, logging, and I/O helpers
- Concurrent delay statistics powered by a production-ready thread pool
- CSV report generator and optional per-node delay printing
- Comprehensive CMake configuration with tests and install target

## Input Format
Clock trees are supplied via a plaintext file (see `examples/clock_tree.txt`):

```
root 0
node 0 2.0        # node <id> <capacitance>
node 1 1.0
edge 0 1 30.0 0.2 # edge <u> <v> <resistance> <wire_capacitance>
```

Comments starting with `#` are ignored. Every node touched by an edge must be declared (capacitance defaults to 0 if omitted). You may override the root via CLI if desired.

## Building
```bash
cmake -S . -B build -DOPENCTS_BUILD_TESTS=ON
cmake --build build -j
```

Run the CLI:
```bash
./build/opencts_ml --input examples/clock_tree.txt --print-delays
```

Install the binary:
```bash
cmake --install build
```

## Testing
```bash
cd build
ctest --output-on-failure
```

Unit tests cover the solver, parser, and statistics pipeline to guard against regressions.
