#include "quant/backtest.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <stdexcept>

namespace {
std::vector<quant::PriceBar> fixture() {
    auto bars = quant::load_price_csv(QUANT_HAND_CHECK_CSV);
    REQUIRE(bars.size() == 5);
    return bars;
}
}

TEST_CASE("Hand-check strategy fills next open and ends long", "[backtest]") {
    const auto result = quant::run_backtest(fixture(), {1, 2, 1000, 0, 0});
    REQUIRE(result.trades.size() == 3);
    REQUIRE(result.equity.size() == 5);
    CHECK(result.equity[1].quantity == 0);
    CHECK(result.trades[0].date == "2024-01-03");
    CHECK(result.trades[0].side == "buy");
    CHECK(result.trades[0].price == 10);
    CHECK(result.trades[0].quantity == Catch::Approx(100));
    CHECK(result.trades[1].side == "sell");
    CHECK(result.trades[1].price == 20);
    CHECK(result.trades[1].cash_after == Catch::Approx(2000));
    CHECK(result.equity[3].quantity == 0);
    CHECK(result.equity.back().quantity == Catch::Approx(80));
    CHECK(result.equity.back().equity == Catch::Approx(2400));
}

TEST_CASE("Close changes cannot affect a same-day fill", "[backtest]") {
    const auto bars = fixture();
    auto changed = bars;
    changed[2].close = 30;
    const auto original = quant::run_backtest(bars, {1, 2, 1000, 0, 0});
    const auto perturbed = quant::run_backtest(changed, {1, 2, 1000, 0, 0});
    REQUIRE_FALSE(original.trades.empty());
    REQUIRE_FALSE(perturbed.trades.empty());
    CHECK(perturbed.trades.front().date == original.trades.front().date);
    CHECK(perturbed.trades.front().price == original.trades.front().price);
    CHECK(perturbed.trades.front().quantity == original.trades.front().quantity);
}

TEST_CASE("Fills and benchmark account for adverse slippage and fees", "[backtest]") {
    const auto result = quant::run_backtest(fixture(), {1, 2, 1111, 100, 1000});
    REQUIRE(result.trades.size() == 3);
    REQUIRE(result.equity.size() == 5);
    CHECK(result.trades[0].price == Catch::Approx(11));
    CHECK(result.trades[0].quantity == Catch::Approx(100));
    CHECK(result.trades[0].fee == Catch::Approx(11));
    CHECK(result.trades[0].notional == Catch::Approx(1100));
    CHECK(result.trades[0].cash_after == 0);
    CHECK(result.trades[1].price == Catch::Approx(18));
    CHECK(result.trades[1].fee == Catch::Approx(18));
    CHECK(result.trades[1].cash_after == Catch::Approx(1782));
    CHECK(result.equity.front().benchmark_equity == Catch::Approx(1000));
    CHECK(result.equity.back().benchmark_equity == Catch::Approx(3000));
}

TEST_CASE("Equal SMAs produce a zero-trade cash strategy", "[backtest]") {
    auto bars = fixture();
    for (auto& bar : bars) {
        bar.close = 10;
    }
    const auto result = quant::run_backtest(bars, {1, 2, 1000, 0, 0});
    CHECK(result.trades.empty());
    REQUIRE(result.equity.size() == bars.size());
    CHECK(result.equity.back().equity == 1000);
    CHECK(result.strategy.total_return == 0);
}

TEST_CASE("Backtest rejects invalid configuration, bars and arithmetic", "[backtest]") {
    auto bars = fixture();
    CHECK_THROWS_AS(quant::run_backtest(bars, {2, 2, 1000, 0, 0}), std::invalid_argument);
    CHECK_THROWS_AS(quant::run_backtest(bars, {1, 5, 1000, 0, 0}), std::invalid_argument);
    CHECK_THROWS_AS(quant::run_backtest(bars, {1, 2, 0, 0, 0}), std::invalid_argument);
    CHECK_THROWS_AS(quant::run_backtest(bars, {1, 2, 1000, 10000, 0}), std::invalid_argument);
    CHECK_THROWS_AS(quant::run_backtest(bars, {1, 2, 1000, 0, -1}), std::invalid_argument);
    CHECK_THROWS_AS(quant::run_backtest(bars, {1, 2, 1e308, 0, 0}), std::overflow_error);
    bars[0].date = "2024-02-31";
    CHECK_THROWS_AS(quant::run_backtest(bars, {1, 2, 1000, 0, 0}), std::invalid_argument);
}

TEST_CASE("Fractional flat closes do not create a rounding-driven trade", "[backtest]") {
    auto bars = fixture();
    for (auto& bar : bars) {
        bar.low = 0.25;
        bar.close = 0.35;
    }
    const auto result = quant::run_backtest(bars, {1, 3, 1000, 0, 0});
    CHECK(result.trades.empty());
}
