#include "quant/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

double checked(double value) {
    if (!std::isfinite(value)) {
        throw std::overflow_error("nonfinite performance calculation");
    }
    return value;
}

} // namespace

Performance compute_performance(const std::vector<double>& equity,
                                double initial_cash,
                                std::size_t periods_per_year) {
    if (equity.empty() || !std::isfinite(initial_cash) || initial_cash <= 0 ||
        periods_per_year == 0) {
        throw std::invalid_argument("performance requires observations, positive finite cash and positive frequency");
    }

    double previous = initial_cash;
    double peak = initial_cash;
    double max_drawdown = 0;
    double mean = 0;
    double squared_deviations = 0;
    std::size_t count = 0;
    for (const double value : equity) {
        if (!std::isfinite(value) || value <= 0) {
            throw std::invalid_argument("equity observations must be positive and finite");
        }
        const double period_return = checked(value / previous - 1);
        // Welford's recurrence computes sample variance in one pass.
        const double delta = checked(period_return - mean);
        ++count;
        mean = checked(mean + delta / static_cast<double>(count));
        squared_deviations = checked(squared_deviations + delta * (period_return - mean));
        previous = value;
        peak = std::max(peak, value);
        max_drawdown = std::max(max_drawdown, (peak - value) / peak);
    }

    const double ratio = checked(equity.back() / initial_cash);
    const double frequency = static_cast<double>(periods_per_year);
    const double volatility = count > 1
        ? checked(std::sqrt((squared_deviations / static_cast<double>(count - 1)) * frequency))
        : 0;
    return {ratio - 1,
            checked(std::pow(ratio, frequency / static_cast<double>(count)) - 1),
            volatility,
            volatility > 0 ? checked(mean * frequency / volatility) : 0,
            max_drawdown};
}

} // namespace quant
