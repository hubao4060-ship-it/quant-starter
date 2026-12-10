#include "quant/report.hpp"

#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

TEST_CASE("Report writers serialize untrusted labels and validate before writing", "[report]") {
    namespace fs = std::filesystem;
    const fs::path input = QUANT_HAND_CHECK_CSV;
    const auto output = fs::current_path() / "quant-report-unit";
    fs::create_directories(output);
    const auto bars = quant::load_price_csv(input);
    const quant::ReportDestination destination{input, output, "A<>&\"\n'\\", true};
    CHECK_THROWS_AS(quant::write_analysis_report(bars, 2, 1, destination), std::invalid_argument);
    REQUIRE_FALSE(fs::exists(output / "analysis.csv"));
    const auto result = quant::run_backtest(bars, {1, 2, 1000, 0, 0});
    quant::write_backtest_report(result, destination);
    const auto read = [&](const char* name) {
        std::ifstream file(output / name);
        REQUIRE(file.is_open());
        return std::string(std::istreambuf_iterator<char>(file), {});
    };
    CHECK(read("summary.json").find(R"(A<>&\"\n'\\)") != std::string::npos);
    CHECK(read("report.html").find("A&lt;&gt;&amp;&quot;") != std::string::npos);
    CHECK_THROWS(quant::write_backtest_report(result, {input, output, "fixture", false}));
    for (const auto* name : {"summary.json", "report.html", "equity.csv", "trades.csv"}) {
        fs::remove(output / name);
    }
    fs::remove(output);
}

#ifdef _WIN32
#include <windows.h>

TEST_CASE("Report publication restores earlier files after a later target is locked", "[report]") {
    namespace fs = std::filesystem;
    const fs::path input = QUANT_HAND_CHECK_CSV;
    const auto output = fs::current_path() / "quant-report-rollback-unit";
    fs::create_directories(output);
    const auto result = quant::run_backtest(quant::load_price_csv(input), {1, 2, 1000, 0, 0});
    const auto read = [](const fs::path& path) {
        std::ifstream file(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(file), {});
    };
    const auto original_input = read(input);
    REQUIRE_FALSE(original_input.empty());
    const auto trades = output / "trades.csv";
    const auto equity = output / "equity.csv";
    std::ofstream(trades, std::ios::binary) << "previous trades";
    std::ofstream(equity, std::ios::binary) << "previous equity";

    {
        const struct LockedFile {
            HANDLE handle;
            ~LockedFile() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
        } lock{CreateFileW(equity.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
        REQUIRE(lock.handle != INVALID_HANDLE_VALUE);
        CHECK_THROWS(quant::write_backtest_report(result, {input, output, "fixture", true}));
    }

    CHECK(read(trades) == "previous trades");
    CHECK(read(equity) == "previous equity");
    CHECK_FALSE(fs::exists(output / "summary.json"));
    CHECK_FALSE(fs::exists(output / "report.html"));
    CHECK(read(input) == original_input);
    REQUIRE_FALSE(read(trades).empty());
    quant::write_backtest_report(result, {input, output, "fixture", true});
    CHECK(read(trades).find("2024-01-05,buy,25,80,2000,0,0") != std::string::npos);
    CHECK(read(output / "summary.json").find(R"("final_equity":2400)") != std::string::npos);
    CHECK(read(input) == original_input);
    for (const auto* name : {"trades.csv", "equity.csv", "summary.json", "report.html"}) {
        fs::remove(output / name);
    }
    CHECK(fs::remove(output));
}
#endif
