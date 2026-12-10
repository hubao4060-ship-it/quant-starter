#include "quant/report.hpp"

#include <charconv>
#include <cmath>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace {
constexpr const char* usage =
    "quant_cli --help | --version\n"
    "quant_cli analyze --input FILE --output DIR [--fast 5 --slow 20] [--overwrite]\n"
    "quant_cli backtest --input FILE --output DIR [--fast 5 --slow 20 --cash 10000\n"
    "    --fee-bps 10 --slippage-bps 5] [--overwrite]\n";

struct Options {
    bool backtest;
    quant::ReportDestination destination{};
    quant::BacktestConfig config{};
};

std::size_t window(std::string_view value) {
    std::size_t result{};
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || result == 0) {
        throw std::invalid_argument("expected a positive integer");
    }
    return result;
}

double decimal(const std::string& value) {
    std::istringstream stream(value);
    stream.imbue(std::locale::classic());
    double result{};
    if (!(stream >> std::noskipws >> result) || !stream.eof() || !std::isfinite(result)) {
        throw std::invalid_argument("expected a finite number");
    }
    return result;
}

Options parse(const std::vector<std::string>& args) {
    if (args.size() < 2) throw std::invalid_argument("specify analyze or backtest");
    const std::string mode = args[1];
    if (mode != "analyze" && mode != "backtest") {
        throw std::invalid_argument("unknown command: " + mode);
    }

    Options options{mode == "backtest"};
    auto& destination = options.destination;
    auto& config = options.config;
    std::unordered_set<std::string> seen;
    for (std::size_t i = 2; i < args.size(); ++i) {
        const std::string key = args[i];
        if (!seen.insert(key).second) throw std::invalid_argument("duplicate option: " + key);
        if (key == "--overwrite") {
            destination.overwrite = true;
            continue;
        }
        const bool cost_option = key == "--cash" || key == "--fee-bps" || key == "--slippage-bps";
        if (key != "--input" && key != "--output" && key != "--fast" && key != "--slow" &&
            !(options.backtest && cost_option)) {
            throw std::invalid_argument("unknown option: " + key);
        }
        if (++i == args.size() || std::string_view(args[i]).empty() ||
            std::string_view(args[i]).substr(0, 2) == "--") {
            throw std::invalid_argument("missing value for " + key);
        }
        const std::string value = args[i];
        try {
            if (key == "--input") destination.input_file = std::filesystem::u8path(value);
            else if (key == "--output") destination.output_directory = std::filesystem::u8path(value);
            else if (key == "--fast") config.fast_window = window(value);
            else if (key == "--slow") config.slow_window = window(value);
            else if (key == "--cash") config.initial_cash = decimal(value);
            else if (key == "--fee-bps") config.fee_bps = decimal(value);
            else config.slippage_bps = decimal(value);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument(key + ": " + error.what());
        }
    }
    if (destination.input_file.empty() || destination.output_directory.empty()) {
        throw std::invalid_argument("--input and --output are required");
    }
    if (config.fast_window >= config.slow_window) {
        throw std::invalid_argument("--fast must be less than --slow");
    }
    if (config.initial_cash <= 0 || config.fee_bps < 0 || config.fee_bps >= 10000 ||
        config.slippage_bps < 0 || config.slippage_bps >= 10000) {
        throw std::invalid_argument("--cash must be positive and costs must be in [0, 10000) bps");
    }
    destination.input_label = destination.input_file.filename().u8string();
    return options;
}


int run(const std::vector<std::string>& args) {
    if (args.size() == 2 && std::string_view(args[1]) == "--help") {
        std::cout << usage;
        return 0;
    }
    if (args.size() == 2 && std::string_view(args[1]) == "--version") {
        std::cout << "quant_cli " QUANT_VERSION "\n";
        return 0;
    }
    try {
        const auto options = parse(args);
        const auto bars = [&] {
            try {
                return quant::load_price_csv(options.destination.input_file);
            } catch (const std::invalid_argument& error) {
                throw std::runtime_error(std::string("invalid input CSV: ") + error.what());
            }
        }();
        const auto& config = options.config;
        if (config.slow_window > bars.size() || (options.backtest && config.slow_window == bars.size())) {
            throw std::invalid_argument(options.backtest
                                            ? "--slow must be smaller than the input row count"
                                            : "--slow cannot exceed the input row count");
        }
        if (options.backtest) {
            quant::write_backtest_report(quant::run_backtest(bars, config), options.destination);
        } else {
            quant::write_analysis_report(bars, config.fast_window, config.slow_window, options.destination);
        }
    } catch (const std::invalid_argument& error) {
        std::cerr << "quant_cli: " << error.what() << '\n' << usage;
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "quant_cli: " << error.what() << '\n';
        return 1;
    }
    return 0;
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    std::vector<std::string> args;
    args.reserve(argc);
    for (int i = 0; i < argc; ++i) args.push_back(std::filesystem::path(argv[i]).u8string());
    return run(args);
}
#else
int main(int argc, char** argv) {
    return run(std::vector<std::string>(argv, argv + argc));
}
#endif
