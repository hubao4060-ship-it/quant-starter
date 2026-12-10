# Agent instructions

## Purpose and layout

Quant Starter is an educational C++17 OHLCV analysis and dual-SMA backtesting
project. Public APIs under `include/quant/` cover analytics, CSV data,
performance statistics, backtesting and reports. Their implementations are
in `src/`. The original demo and `quant_cli` entry point are in `app/`.
Synthetic data and its provenance are in `data/`, Catch2 and CLI integration
tests in `tests/`, and Google Benchmark cases in `benchmarks/`.
`Doxyfile` configures Doxygen with `docs/index.md` as the homepage. GitHub
Actions and Pages use `.github/workflows/ci.yml`. Pinned upstream archives and
licenses live under `third_party/`. `CLAUDE.md` references this file.

## Commands

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure --no-tests=error
./build/quant_demo
./build/quant_cli analyze --input data/sample_prices.csv --output build/examples/analysis
./build/quant_cli backtest --input data/sample_prices.csv --output build/examples/backtest
./build/quant_benchmark --benchmark_min_time=0.1s --benchmark_repetitions=3 --benchmark_out=build/benchmark.json --benchmark_out_format=json
cmake --build build --config Release --target docs
```

With Visual Studio, executables are in `build/Release/` and use the `.exe`
suffix. Install Doxygen before configuration to enable the docs target.
Use a fresh output directory or pass `--overwrite` to replace generated files.

## Style and verification

- Use C++17, four spaces, snake_case for functions and variables, PascalCase
  for types, and small functions with explicit error handling.
- Document public interfaces, parameters, results and exceptions with Doxygen.
- Keep domain code independent of benchmark and test frameworks.
- Preserve the analytics API and its regression tests. Add regression
  coverage for changed calculations or error handling.
- Build and run CTest before finishing code changes. Exercise both CLI modes
  for end-to-end changes. Run the benchmark and docs target for changes in
  those areas. Doxygen treats warnings as errors.
- Validate workflow changes with actionlint. Report actual local checks and
  cite hosted CI for the revision under review. Verify the live Pages URL
  before claiming publication.
- Change CI/CD, deployment settings and pinned dependency checksums only
  within user-authorized scope. Keep archive contents intact.
- Keep credentials, private datasets and generated outputs out of version
  control. Preserve failing tests while diagnosing failures.
