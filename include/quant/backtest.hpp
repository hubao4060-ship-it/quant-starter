#pragma once

#include "quant/data.hpp"
#include "quant/statistics.hpp"

namespace quant {

/// Parameters for a long-only fractional-unit SMA strategy.
struct BacktestConfig {
    std::size_t fast_window = 5; ///< Number of closes in the fast average.
    std::size_t slow_window = 20; ///< Number of closes in the slow average.
    double initial_cash = 10000; ///< Initial capital in price currency.
    double fee_bps = 10; ///< Fee on fill notional, in basis points.
    double slippage_bps = 5; ///< Adverse open-price adjustment, in basis points.
};

/// One completed next-open market fill.
struct Trade {
    std::string date; ///< Session of execution.
    std::string side; ///< Fill direction, buy or sell.
    double price; ///< Execution price including slippage.
    double quantity; ///< Positive number of units exchanged.
    double notional; ///< Execution price times quantity.
    double fee; ///< Fee in price currency.
    double cash_after; ///< Cash balance immediately following the fill.
};

/// Holdings and mark-to-market valuations following a close.
struct EquityPoint {
    std::string date; ///< Session of valuation.
    double close; ///< Closing price.
    double cash; ///< Strategy cash balance.
    double quantity; ///< Units held by the strategy.
    double equity; ///< Cash plus closing value of strategy holdings.
    double benchmark_equity; ///< Closing value of the buy-and-hold portfolio.
    double drawdown; ///< Strategy fraction below its running peak.
};

/// Full backtest record, ending with the final close valuation.
struct BacktestResult {
    BacktestConfig config; ///< Parameters used.
    std::vector<Trade> trades; ///< Chronological strategy fills.
    std::vector<EquityPoint> equity; ///< One valuation per session.
    Performance strategy; ///< Strategy performance.
    Performance benchmark; ///< Buy-and-hold performance.
};

/// Simulate close-generated dual-SMA signals filled at the following open.
/// @param bars Chronological daily bars with at least slow_window + 1 observations.
/// @param config Strategy and transaction-cost parameters.
/// @return Trade history, close valuations and performance for both portfolios.
/// @throws std::invalid_argument If the bars or parameters are invalid.
/// @throws std::overflow_error If arithmetic produces a nonfinite result.
BacktestResult run_backtest(const std::vector<PriceBar>& bars, const BacktestConfig& config);

} // namespace quant
