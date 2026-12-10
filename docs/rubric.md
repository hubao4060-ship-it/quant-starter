# Grading checklist

The assignment has six criteria worth 20 points. Open the
[CI workflow runs](https://github.com/hubao4060-ship-it/quant-starter/actions/workflows/ci.yml)
and select the submitted commit. The job steps contain logs and the run
summary contains artifact downloads.

| Criterion | Points | Repository evidence | Hosted verification |
| --- | ---: | --- | --- |
| 1. Public repository and structure | 2 | [Public GitHub repository](https://github.com/hubao4060-ship-it/quant-starter) with separate folders for [implementation](../src), [tests](../tests), and [benchmarks](../benchmarks). The [README](../README.md#build-and-run) explains the project purpose and build commands. | Open the public repository at the submitted revision. |
| 2. Automatic build | 4 | [CMakeLists.txt](../CMakeLists.txt) and the [workflow](../.github/workflows/ci.yml), triggered on every push. | Check the Configure and Build steps for successful GCC and MSVC Release builds. |
| 3. Unit tests | 4 | [Catch2 C++ tests](../tests) registered through [CMake](../CMakeLists.txt). | Check **Run CTest** for automatic execution and passing results in both Release jobs. |
| 4. Performance measurement | 4 | [Google Benchmark cases](../benchmarks/analytics_benchmark.cpp). | Check **Run benchmarks** for automated timing and results in the CI console. The run also saves console output and JSON in the two platform benchmark artifacts. |
| 5. Automatic documentation publication | 4 | [Doxyfile](../Doxyfile), [publication workflow](../.github/workflows/ci.yml), and the [Pages link in the README](../README.md). | Check **Generate Doxygen documentation and attach example report**, **Package Pages documentation**, and **Publish documentation** on an eligible default-branch run. Open the [published Pages site](https://hubao4060-ship-it.github.io/quant-starter/). |
| 6. AI agent configuration | 2 | Root [AGENTS.md](../AGENTS.md) covers purpose, structure, build, test and benchmark commands, style, and agent restrictions. [CLAUDE.md](../CLAUDE.md) contains `@AGENTS.md`. | Inspect both files at the submitted revision. |

The assignment awards full credit for criteria 2–5 only after successful
execution in hosted CI/CD. The Version 2.0.0 code baseline 901d07e passed [hosted CI and Pages deployment](https://github.com/hubao4060-ship-it/quant-starter/actions/runs/48514217753).
Use a successful run and confirmed deployment for the submitted revision,
including subsequent documentation changes, as evidence.

## Additional project evidence

- The [hand-check fixture](../tests/fixtures/hand_check.csv) and
  [demonstration steps](../README.md) show the expected fills and final
  equity. The [backtest tests](../tests/backtest_test.cpp) cover trade timing.
- **Analyze synthetic sample and run backtest** exercises both CLI modes.
  The `synthetic-example-outputs` artifact includes the generated files.
  After publication, the Pages homepage links to **Sample backtest report**.
- **Run instrumented CTest** runs a separate Linux ASan and UBSan build.
