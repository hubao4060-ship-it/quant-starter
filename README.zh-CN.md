# Quant Starter 2.0.0

这个 C++17 项目从日线 OHLCV CSV 计算收益率、均线和回撤，并用历史数据模拟
双均线策略，可输出 CSV、JSON 和 HTML。样本行情由固定公式合成。

在仓库根目录运行下列命令。需要 CMake 3.20 或以上版本和支持 C++17 的编译器。
Catch2 和 Google Benchmark 已随源码提供。

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure --no-tests=error
./build/quant_cli analyze --input data/sample_prices.csv --output build/examples/analysis
./build/quant_cli backtest --input data/sample_prices.csv --output build/examples/backtest
~~~

Windows 使用 Visual Studio 2022 时，配置阶段加上 -G "Visual Studio 17 2022"
和 -A x64，运行 .\build\Release\quant_cli.exe。打开
build/examples/backtest/report.html 查看净值曲线、指标和成交笔数；
逐笔成交明细见同目录的 trades.csv。
准备好 Doxygen 后，可构建 docs 目标并打开 build/docs/html/index.html。

[英文及俄文 README](README.md) · [五分钟答辩指南](docs/defense.zh-CN.md) ·
[统计、数据与输出格式](docs/methodology.md) · [验收证据](docs/rubric.md)
