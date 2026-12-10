#include "quant/backtest.hpp"
#include "quant/analytics.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

struct BuyFill {
    double price;
    double quantity;
    double notional;
    double fee;
};

double checked(double value) {
    if (!std::isfinite(value)) {
        throw std::overflow_error("nonfinite backtest calculation");
    }
    return value;
}

double positive(double value) {
    if (checked(value) <= 0) {
        throw std::overflow_error("backtest calculation underflowed");
    }
    return value;
}

BuyFill buy(double cash, double open, double fee_rate, double slippage) {
    const double price = positive(open * (1 + slippage));
    const double quantity = positive((cash / (1 + fee_rate)) / price);
    const double notional = positive(quantity * price);
    return {price, quantity, notional, notional * fee_rate};
}

bool valid_bps(double value) {
    return std::isfinite(value) && value >= 0 && value < 10000;
}

} // namespace

BacktestResult run_backtest(const std::vector<PriceBar>& bars, const BacktestConfig& config) {
    if (!std::isfinite(config.initial_cash) || config.initial_cash <= 0 ||
        config.fast_window == 0 || config.fast_window >= config.slow_window ||
        config.slow_window >= bars.size() ||
        !valid_bps(config.fee_bps) || !valid_bps(config.slippage_bps)) {
        throw std::invalid_argument("invalid cash, cost, SMA windows or backtest history length");
    }
    validate_bars(bars);
    std::vector<double> closes;
    closes.reserve(bars.size());
    for (const auto& bar : bars) {
        closes.push_back(bar.close);
    }
    const auto fast = moving_average(closes, config.fast_window);
    const auto slow = moving_average(closes, config.slow_window);

    const double fee_rate = config.fee_bps / 10000;
    const double slippage = config.slippage_bps / 10000;
    const auto benchmark = buy(config.initial_cash, bars.front().open, fee_rate, slippage);
    BacktestResult result{};
    result.config = config;
    result.equity.reserve(bars.size());
    std::vector<double> strategy_equity;
    std::vector<double> benchmark_equity;
    strategy_equity.reserve(bars.size());
    benchmark_equity.reserve(bars.size());

    double cash = config.initial_cash;
    double quantity = 0;
    double peak = cash;
    bool desired_long = false;
    std::size_t equal_close_start = 0;
    for (std::size_t i = 0; i < bars.size(); ++i) {
        const auto& bar = bars[i];
        // The order at this open comes from the previous close.
        if (desired_long && quantity == 0) {
            const auto fill = buy(cash, bar.open, fee_rate, slippage);
            cash = 0;
            quantity = fill.quantity;
            result.trades.push_back({bar.date, "buy", fill.price, quantity, fill.notional,
                                     fill.fee, cash});
        } else if (!desired_long && quantity > 0) {
            const double price = positive(bar.open * (1 - slippage));
            const double notional = positive(price * quantity);
            const double fee = notional * fee_rate;
            cash = positive(notional - fee);
            result.trades.push_back({bar.date, "sell", price, quantity, notional, fee, cash});
            quantity = 0;
        }

        const double equity = positive(cash + bar.close * quantity);
        const double comparator = positive(benchmark.quantity * bar.close);
        peak = std::max(peak, equity);
        const double drawdown = (peak - equity) / peak;
        result.equity.push_back({bar.date, bar.close, cash, quantity, equity, comparator, drawdown});
        strategy_equity.push_back(equity);
        benchmark_equity.push_back(comparator);

        if (i > 0 && bar.close != bars[i - 1].close) {
            equal_close_start = i;
        }
        if (i >= config.slow_window - 1) {
            const auto slow_start = i - (config.slow_window - 1);
            const auto fast_start = i - (config.fast_window - 1);
            // A completely flat window has equal means even if summation rounds.
            desired_long = slow_start < equal_close_start && fast[fast_start] > slow[slow_start];
        }
    }

    result.strategy = compute_performance(strategy_equity, config.initial_cash);
    result.benchmark = compute_performance(benchmark_equity, config.initial_cash);
    return result;
}

} // namespace quant
