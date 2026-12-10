#include "quant/data.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>
#include <stdexcept>

namespace {
const std::string header = "date,open,high,low,close,volume\n";
}

TEST_CASE("CSV accepts BOM, CRLF, quotes, leap day and uint64 max", "[data]") {
    std::istringstream input("\xEF\xBB\xBF date,open,high,low,close,volume\r\n"
                             "\r\n \"2024-02-29\" ,\"1.25\", 2,1,1,18446744073709551615\r\n");
    const auto bars = quant::read_price_csv(input);
    REQUIRE(bars.size() == 1);
    CHECK(bars[0].date == "2024-02-29");
    CHECK(bars[0].open == 1.25);
    CHECK(bars[0].volume == UINT64_MAX);
}

TEST_CASE("CSV reports the physical line of invalid fields", "[data]") {
    const auto row = GENERATE("2023-02-29,1,2,1,1,0", "1900-02-29,1,2,1,1,0",
                              "0000-01-01,1,2,1,1,0", "2024-01-01,1,2,1,1",
                              "2024-01-01,1,2,1,1,0,", "2024-01-01,1,2,1,1,0.5",
                              "2024-01-01,1,2,1,1,-1", "2024-01-01,1,2,1,1,18446744073709551616",
                              "2024-01-01,1x,2,1,1,0", "2024-01-01,0,2,1,1,0",
                              "2024-01-01,nan,2,1,1,0", "2024-01-01,1,inf,1,1,0",
                              "2024-01-01,1,2,1.5,1,0", "2024-01-01,1,2,1,3,0",
                              "2024-01-01,\"1\n\",2,1,1,0", "2024-01-01,\"1\"junk,2,1,1,0");
    std::istringstream input(header + "\n" + row);
    CHECK_THROWS_WITH(quant::read_price_csv(input), Catch::Matchers::StartsWith("line 3:"));
}

TEST_CASE("CSV rejects a reordered header", "[data]") {
    std::istringstream input("date,high,open,low,close,volume\n");
    CHECK_THROWS_WITH(quant::read_price_csv(input), Catch::Matchers::StartsWith("line 1:"));
}

TEST_CASE("CSV rejects duplicate and descending dates", "[data]") {
    const auto date = GENERATE("2024-01-02", "2024-01-01");
    std::istringstream input(header + "2024-01-02,1,2,1,1,0\n" + date + ",1,2,1,1,0");
    CHECK_THROWS_WITH(quant::read_price_csv(input), Catch::Matchers::StartsWith("line 3:"));
}

TEST_CASE("CSV fails on stream errors", "[data]") {
    std::istringstream input(header);
    input.setstate(std::ios::badbit);
    CHECK_THROWS_AS(quant::read_price_csv(input), std::runtime_error);
}

TEST_CASE("Direct bar validation rejects invalid prices", "[data]") {
    CHECK_THROWS_AS(quant::validate_bars({{"2024-01-01", 1, 2, 1, 3, 0}}),
                    std::invalid_argument);
}
