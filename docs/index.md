# Quant Starter 2.0.0

- [Отчёт для преподавателя: требования, архитектура, постанализ](coursework.ru.md)
- [中文讲解与答辩准备](coursework.zh-CN.md)

Quant Starter is a C++17 library and offline CLI for daily OHLCV analysis and
a long-only, fractional-unit SMA backtest. Signals generated at the close
execute at the next open. Strategy and buy-and-hold equity include modeled
costs.

- [Repository and quick start](https://github.com/hubao4060-ship-it/quant-starter)
- [Methodology and output schemas](methodology.md)
- [Sample backtest report](examples/report.html) in the CI-built site
- [CI jobs and artifacts](https://github.com/hubao4060-ship-it/quant-starter/actions/workflows/ci.yml)

The example report uses deterministic synthetic bars. To generate it locally
after building the documentation, run `quant_cli backtest --input
data/sample_prices.csv --output build/docs/html/examples` from the repository
root with your executable path.

Open **Namespaces > quant** for the API. The original `simple_returns` function
returns fractional consecutive price changes. The original `moving_average`
function returns one value per complete window. Use CTest for regression and
CLI checks, and the Release Google Benchmark executable for timing.
