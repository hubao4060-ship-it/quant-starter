# Quant Starter 2.0.0

**Для преподавателя:** [отчёт по замечаниям: требования, архитектура и постанализ](docs/coursework.ru.md).
**中文讲解：** [需求、架构与事后分析](docs/coursework.zh-CN.md).

C++17 OHLCV analysis and a reproducible long-only dual-SMA backtest for a
software engineering course. The original returns and moving-average API is
also available through `quant_demo`.

<!-- repository-links:start -->
[Repository](https://github.com/hubao4060-ship-it/quant-starter) | [CI and benchmark logs](https://github.com/hubao4060-ship-it/quant-starter/actions/workflows/ci.yml) | [Published API documentation](https://hubao4060-ship-it.github.io/quant-starter/)
<!-- repository-links:end -->

[中文快速开始](README.zh-CN.md) · [答辩指南](docs/defense.zh-CN.md) · [Methodology and output schemas](docs/methodology.md) · [Grading checklist](docs/rubric.md)

## Build and run

Use a C++17 compiler and CMake 3.20 or later. Install Doxygen before configuring
if you need the documentation target. The build uses bundled, SHA-256-verified
Catch2 3.7.1 and Google Benchmark 1.9.1 archives. The application runs offline
without Python or service accounts.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure --no-tests=error
./build/quant_demo
./build/quant_cli --version
./build/quant_cli analyze --input data/sample_prices.csv --output build/examples/analysis
./build/quant_cli backtest --input data/sample_prices.csv --output build/examples/backtest
./build/quant_benchmark --benchmark_min_time=0.1s --benchmark_repetitions=3 --benchmark_out=build/benchmark.json --benchmark_out_format=json
cmake --build build --config Release --target docs
cmake --install build --config Release --prefix build/install
```

For Visual Studio 2022 with C++ tools, configure in a fresh build directory
with `cmake -S . -B build -G "Visual Studio 17 2022" -A x64` and use
`./build/Release/quant_cli.exe`, `./build/Release/quant_demo.exe`, and
`./build/Release/quant_benchmark.exe` in PowerShell. Specify
`-DBUILD_TESTING=OFF -DQUANT_BUILD_BENCHMARKS=OFF` for an application-only build.
Installation places the CLI in `bin/` and sample data in
`share/quant-starter/` under the selected prefix. Local Doxygen output starts
at `build/docs/html/index.html`.

## CSV and CLI options

Use the header `date,open,high,low,close,volume` in that order. Dates must be
valid, strictly increasing Gregorian `YYYY-MM-DD`. Prices must be finite and
positive, with low and high bounding open and close. Volume is an unsigned
64-bit integer. See [data provenance](data/README.md) for the deterministic
synthetic sample and [methodology](docs/methodology.md) for parsing details.

```text
quant_cli --help | --version
quant_cli analyze --input FILE --output DIR [--fast 5 --slow 20] [--overwrite]
quant_cli backtest --input FILE --output DIR [--fast 5 --slow 20 --cash 10000
    --fee-bps 10 --slippage-bps 5] [--overwrite]
```

Use `1 <= fast < slow`. Analyze needs at least `slow` rows and backtest needs
at least `slow + 1`. Cash must be finite and positive. Each cost is in
`[0, 10000)` basis points. Use a fresh output directory for each run, or pass
`--overwrite` to replace generated files while protecting the input. Quote
paths containing spaces. For a CSV error, look for the physical line number
and correct the header, date, ordering or field value cited by the CLI. Close
open report files if the operating system locks them during replacement.
If backup cleanup fails after all reports are published, the CLI still exits
successfully and prints a warning to stderr with the retained staging path.

## Five-minute demonstration

1. Run the sample commands above. Inspect `analysis.csv` for blank warm-up SMA
   cells and open `build/examples/backtest/report.html` in a browser.
2. Compare strategy equity with buy-and-hold. With default parameters, the
   synthetic 160-row fixture produces 9 strategy fills and final equities
   of about 10,702.21 and 11,837.35 respectively.
3. Verify next-open execution with an independent five-row fixture.

   ```sh
   ./build/quant_cli backtest --input tests/fixtures/hand_check.csv --output build/examples/hand-check --fast 1 --slow 2 --cash 1000 --fee-bps 0 --slippage-bps 0
   ```

   Starting from 1,000 cash, buy 100 at 10 on Jan 3, sell 100 at 20 on Jan 4,
   and buy 80 at 25 on Jan 5. The final close of 30 values those 80 units
   at 2,400. Buy-and-hold ends at 3,000. Compare with `trades.csv` and
   `equity.csv`.
4. Open the CI run for the revision being demonstrated. Find the Linux and
   Windows CTest logs, each platform's benchmark console and JSON artifact,
   and the Linux synthetic outputs and Doxygen artifacts.

## CI and publication

GCC on Ubuntu 24.04 and MSVC on Windows Server 2022 build Release, run CTest,
execute both CLI modes and archive benchmark logs and JSON. Linux also builds
Doxygen and runs a separate ASan/UBSan job. Default-branch pushes and manual
runs can publish the validated Linux HTML, including `examples/report.html`,
to Pages. In a fork, select **GitHub Actions** as the Pages source.

Version 2.0.0 code baseline `901d07e` passed [hosted CI and Pages deployment](https://github.com/hubao4060-ship-it/quant-starter/actions/runs/48514217753).
For later revisions, including documentation updates, select the workflow run
for the submitted commit rather than treating this baseline as proof of every change.

## По-русски

Quant Starter 2.0.0 — учебный проект на C++17. Команда `analyze` вычисляет
доходности, скользящие средние и просадки. Команда `backtest` сравнивает
стратегию двух скользящих средних с покупкой и удержанием. Сигнал формируется
по цене закрытия, а сделка исполняется на следующем открытии. Модель учитывает
комиссию, проскальзывание и дробные позиции. Открытая позиция в конце ряда
оценивается по последней цене закрытия.

Пример содержит 160 синтетических свечей. Для проверки вручную используйте
пять строк из `tests/fixtures/hand_check.csv` и параметры из демонстрации:
итог стратегии 2 400, итог покупки и удержания 3 000. Сборка выполняется через
CMake, тесты запускаются через CTest. В журналах GitHub Actions найдите сборки
GCC и MSVC, результаты Google Benchmark, архив примеров и документацию
Doxygen. При проверке версии 2.0.0 сверяйте коммит запуска CI и публикации Pages.
