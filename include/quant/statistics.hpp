#pragma once

#include <cstddef>
#include <vector>

namespace quant {

/// Performance of an equity series measured against initial capital.
struct Performance {
    double total_return; ///< Fractional change from initial to final equity.
    double annualized_return; ///< Geometrically annualized total return.
    double annualized_volatility; ///< Annualized sample standard deviation.
    double sharpe_ratio; ///< Annualized Sharpe assuming zero risk-free return.
    double max_drawdown; ///< Largest fractional decline from a running peak.
};

/// Compute performance using initial cash as the first return and drawdown anchor.
/// @param equity Positive finite close equity observations.
/// @param initial_cash Positive finite initial cash.
/// @param periods_per_year Positive annualization frequency.
/// @return Annualized and cumulative performance measures.
/// @throws std::invalid_argument If inputs are empty or outside their domains.
/// @throws std::overflow_error If arithmetic produces a nonfinite result.
Performance compute_performance(const std::vector<double>& equity,
                                double initial_cash,
                                std::size_t periods_per_year = 252);

} // namespace quant
