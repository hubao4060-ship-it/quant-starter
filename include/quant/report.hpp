#pragma once

#include "quant/backtest.hpp"

namespace quant {

/// Explicit inputs to the report writers' filesystem boundary.
struct ReportDestination {
    std::filesystem::path input_file; ///< Source CSV protected from replacement.
    std::filesystem::path output_directory; ///< Directory for the named report artifacts.
    std::string input_label; ///< UTF-8 provenance label for JSON and HTML.
    bool overwrite = false; ///< Allow replacement of existing generated files.
};

/// Compute close analytics and write analysis.csv and summary.json.
/// @param bars Chronological, validated OHLCV observations.
/// @param fast_window Number of closes in the fast average.
/// @param slow_window Number of closes in the slow average.
/// @param destination Output location and provenance.
/// @note If cleanup fails after publication, writes a warning with the retained staging path to std::clog.
/// @throws std::invalid_argument For invalid bars or window sizes.
/// @throws std::runtime_error If serialization or output fails.
void write_analysis_report(const std::vector<PriceBar>& bars, std::size_t fast_window,
                           std::size_t slow_window, const ReportDestination& destination);

/// Write trades.csv, equity.csv, summary.json, and a standalone report.html.
/// @param result Complete result from run_backtest.
/// @param destination Output location and provenance.
/// @note If cleanup fails after publication, writes a warning with the retained staging path to std::clog.
/// @throws std::invalid_argument If the equity history is empty.
/// @throws std::runtime_error If serialization or output fails.
void write_backtest_report(const BacktestResult& result, const ReportDestination& destination);

} // namespace quant
