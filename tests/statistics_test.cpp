#include "quant/statistics.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>

TEST_CASE("Performance uses initial anchor and sample return variance", "[statistics]") {
    const auto result = quant::compute_performance({100, 80, 120}, 100, 3);
    CHECK(result.total_return == Catch::Approx(0.2));
    CHECK(result.annualized_return == Catch::Approx(0.2));
    CHECK(result.max_drawdown == Catch::Approx(0.2));
    CHECK(result.annualized_volatility == Catch::Approx(std::sqrt(0.39)));
    CHECK(result.sharpe_ratio == Catch::Approx(0.3 / std::sqrt(0.39)));
}

TEST_CASE("Flat equity has zero volatility and Sharpe", "[statistics]") {
    const auto result = quant::compute_performance({100, 100, 100}, 100);
    CHECK(result.annualized_volatility == 0);
    CHECK(result.sharpe_ratio == 0);
    CHECK(quant::compute_performance({80}, 100).max_drawdown == Catch::Approx(0.2));
}

TEST_CASE("Performance rejects invalid inputs and nonfinite arithmetic", "[statistics]") {
    CHECK_THROWS_AS(quant::compute_performance({}, 100), std::invalid_argument);
    CHECK_THROWS_AS(quant::compute_performance({0}, 100), std::invalid_argument);
    CHECK_THROWS_AS(quant::compute_performance({100}, 0), std::invalid_argument);
    CHECK_THROWS_AS(quant::compute_performance({100}, 100, 0), std::invalid_argument);
    CHECK_THROWS_AS(quant::compute_performance({1e300}, 1), std::overflow_error);
}
