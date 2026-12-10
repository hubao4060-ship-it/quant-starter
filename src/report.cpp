#include "quant/report.hpp"
#include "quant/analytics.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace quant {
namespace {
namespace fs = std::filesystem;
using Artifacts = std::vector<std::pair<const char*, std::string>>;

std::ostringstream formatted() {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.precision(std::numeric_limits<double>::max_digits10);
    return out;
}

double number(double value) {
    if (!std::isfinite(value)) throw std::runtime_error("cannot export a nonfinite value");
    return value;
}

// Preserve Unicode provenance while keeping JSON valid for byte-oriented filesystem paths.
std::string utf8_label(std::string_view value) {
    std::string result;
    for (std::size_t i = 0; i < value.size();) {
        const auto lead = static_cast<unsigned char>(value[i]);
        const std::size_t count = lead < 0x80 ? 1
                                : lead >= 0xc2 && lead <= 0xdf ? 2
                                : lead >= 0xe0 && lead <= 0xef ? 3
                                : lead >= 0xf0 && lead <= 0xf4 ? 4
                                : 0;
        bool valid = count != 0 && count <= value.size() - i;
        for (std::size_t offset = 1; valid && offset < count; ++offset) {
            const auto next = static_cast<unsigned char>(value[i + offset]);
            valid = next >= 0x80 && next <= 0xbf;
            if (offset == 1) {
                valid = valid && !(lead == 0xe0 && next < 0xa0)
                              && !(lead == 0xed && next > 0x9f)
                              && !(lead == 0xf0 && next < 0x90)
                              && !(lead == 0xf4 && next > 0x8f);
            }
        }
        if (valid) {
            result.append(value.substr(i, count));
            i += count;
        } else {
            result += "\xef\xbf\xbd";
            ++i;
        }
    }
    return result;
}

std::string json_string(std::string_view value) {
    std::string result = "\"";
    for (unsigned char byte : utf8_label(value)) {
        switch (byte) {
        case '"': result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default:
            if (byte < 32) {
                constexpr char hex[] = "0123456789abcdef";
                result += "\\u00";
                result += hex[byte >> 4];
                result += hex[byte & 15];
            } else {
                result += static_cast<char>(byte);
            }
        }
    }
    return result + '"';
}

std::string html_text(std::string_view value) {
    std::string result;
    for (char character : utf8_label(value)) {
        switch (character) {
        case '&': result += "&amp;"; break;
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '"': result += "&quot;"; break;
        case '\'': result += "&#39;"; break;
        default: result += character;
        }
    }
    return result;
}

void check_destination(const ReportDestination& destination, const Artifacts& artifacts, const fs::path& staging = {}) {
    const auto& directory = destination.output_directory;
    if (fs::exists(directory)) {
        if (!fs::is_directory(directory)) throw std::runtime_error("output must be a directory");
        if (!destination.overwrite) {
            for (const auto& entry : fs::directory_iterator(directory)) {
                if (entry.path().filename() != staging.filename()) {
                    throw std::runtime_error("output directory is nonempty; use --overwrite to replace generated files");
                }
            }
        }
    }
    for (const auto& artifact : artifacts) {
        const auto target = directory / artifact.first;
        const auto status = fs::symlink_status(target);
        if (fs::is_symlink(status) || (fs::exists(status) && !fs::is_regular_file(status))) {
            throw std::runtime_error("output target must be a regular file: " + target.u8string());
        }
        if (fs::exists(status) && fs::equivalent(destination.input_file, target)) {
            throw std::runtime_error("output would replace the input file: " + target.u8string());
        }
    }
}

struct Publication {
    fs::path candidate;
    fs::path target;
    fs::path backup;
    bool backed_up = false;
    bool installed = false;
};

std::error_code restore_artifacts(const std::vector<Publication>& files) {
    std::error_code first_error;
    for (auto file = files.rbegin(); file != files.rend(); ++file) {
        std::error_code error;
        if (file->backed_up) {
            fs::rename(file->backup, file->target, error);
        } else if (file->installed) {
            fs::remove(file->target, error);
        }
        if (error && !first_error) first_error = error;
    }
    return first_error;
}

void write_artifacts(const ReportDestination& destination, const Artifacts& artifacts) {
    check_destination(destination, artifacts);
    const auto& directory = destination.output_directory;
    fs::create_directories(directory);

    // Stage on the destination filesystem before publishing any artifact.
    std::random_device random;
    const auto parent = fs::canonical(directory);
    fs::path staging;
    do {
        staging = parent / (".quant-report-" + std::to_string(random()));
    } while (!fs::create_directory(staging));

    std::vector<Publication> files;
    try {
        files.reserve(artifacts.size());
        for (const auto& artifact : artifacts) {
            files.push_back({staging / artifact.first, directory / artifact.first,
                             staging / (std::string("previous-") + artifact.first)});
            std::ofstream out;
            out.exceptions(std::ios::failbit | std::ios::badbit);
            out.open(files.back().candidate, std::ios::binary);
            out << artifact.second;
            out.close();
        }

        check_destination(destination, artifacts, staging);
        for (auto& file : files) {
            if (fs::exists(file.target)) {
                fs::rename(file.target, file.backup);
                file.backed_up = true;
            }
            fs::rename(file.candidate, file.target);
            file.installed = true;
        }
    } catch (const std::exception& failure) {
        const auto rollback_error = restore_artifacts(files);
        if (rollback_error) {
            throw std::runtime_error(std::string("report publication failed: ") + failure.what() +
                                     "; rollback incomplete (" + rollback_error.message() +
                                     "); recovery files retained in " + staging.u8string());
        }
        std::error_code ignored;
        for (const auto& file : files) fs::remove(file.candidate, ignored);
        fs::remove(staging, ignored);
        throw;
    }

    // Once all candidates are published, the previous versions can be removed.
    std::error_code cleanup_error;
    for (const auto& file : files) {
        if (file.backed_up) fs::remove(file.backup, cleanup_error);
        if (cleanup_error) break;
    }
    if (!cleanup_error) fs::remove(staging, cleanup_error);
    if (cleanup_error) {
        std::clog << "warning: report published, but cleanup failed (" << cleanup_error.message()
                  << "); remaining files retained in " << staging.u8string() << '\n';
    }
}

struct Metric {
    const char* key;
    const char* heading;
    double Performance::*value;
    bool percent;
};

constexpr Metric metrics[] = {
    {"total_return", "Total return", &Performance::total_return, true},
    {"annualized_return", "Annualized return", &Performance::annualized_return, true},
    {"annualized_volatility", "Annualized volatility", &Performance::annualized_volatility, true},
    {"sharpe_ratio", "Sharpe ratio", &Performance::sharpe_ratio, false},
    {"max_drawdown", "Maximum drawdown", &Performance::max_drawdown, true},
};

std::string metrics_json(const Performance& performance) {
    auto out = formatted();
    out << '{';
    const char* separator = "";
    for (const auto& metric : metrics) {
        out << separator << json_string(metric.key) << ':' << number(performance.*metric.value);
        separator = ",";
    }
    out << '}';
    return out.str();
}

std::string config_json(const BacktestConfig& config, bool backtest) {
    auto out = formatted();
    out << "{\"fast_window\":" << config.fast_window << ",\"slow_window\":" << config.slow_window;
    if (backtest) {
        out << ",\"initial_cash\":" << number(config.initial_cash)
            << ",\"fee_bps\":" << number(config.fee_bps)
            << ",\"slippage_bps\":" << number(config.slippage_bps);
    }
    out << '}';
    return out.str();
}

std::string summary_prefix(const char* mode, const ReportDestination& destination,
                           std::size_t count, const BacktestConfig& config) {
    auto out = formatted();
    out << "{\n  \"schema_version\":1,\n  \"mode\":" << json_string(mode)
        << ",\n  \"input\":" << json_string(destination.input_label)
        << ",\n  \"row_count\":" << count << ",\n  \"periods_per_year\":252,\n  \"config\":"
        << config_json(config, std::string_view(mode) == "backtest");
    return out.str();
}

std::string display(double value) {
    auto out = formatted();
    out << std::setprecision(5) << value;
    return out.str();
}

void chart(std::ostream& out, const std::vector<EquityPoint>& equity) {
    double low = equity.front().equity;
    double high = low;
    for (const auto& row : equity) {
        low = std::min({low, row.equity, row.benchmark_equity});
        high = std::max({high, row.equity, row.benchmark_equity});
    }
    out << R"(<svg viewBox="0 0 800 280" role="img" aria-label="Strategy and buy-and-hold account equity across daily closes">)"
        << R"(<path d="M88 20V245H780 M88 132.5H780 M88 20H780" fill="none" stroke="#cbd5e1"/>)"
        << "<text x=\"80\" y=\"25\">" << display(high) << "</text>"
        << "<text x=\"80\" y=\"248\">" << display(low) << "</text>";
    out << std::fixed << std::setprecision(2);
    for (const auto& curve : {std::make_pair(&EquityPoint::benchmark_equity, "#a34a09"),
                              std::make_pair(&EquityPoint::equity, "#096b66")}) {
        out << "<polyline fill=\"none\" stroke=\"" << curve.second << "\" stroke-width=\"3\" points=\"";
        for (std::size_t i = 0; i < equity.size(); ++i) {
            const double x = 88 + 692.0 * i / std::max<std::size_t>(1, equity.size() - 1);
            const double value = equity[i].*curve.first;
            const double y = low == high ? 132.5 : 245 - 225 * ((value - low) / (high - low));
            out << x << ',' << y << ' ';
        }
        out << "\"/>";
    }
    out << "<text x=\"88\" y=\"271\" style=\"text-anchor:start\">" << html_text(equity.front().date)
        << "</text><text x=\"780\" y=\"271\">" << html_text(equity.back().date) << "</text></svg>";
}

std::string render_html(const BacktestResult& result, const std::string& label) {
    auto out = formatted();
    const auto& final = result.equity.back();
    const auto& config = result.config;
    out << R"(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>SMA backtest report</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f1f5f9;color:#152737;font:16px/1.55 system-ui,sans-serif}
main{max-width:1000px;margin:auto;padding:clamp(12px,4vw,40px)}h1,h2,p{margin:0 0 .65rem}
header{padding:12px 0 16px}header p{overflow-wrap:anywhere}section{background:white;border:1px solid #cbd5e1;border-radius:12px;padding:clamp(10px,3vw,24px);margin-bottom:16px}
.cards{display:flex;flex-wrap:wrap;gap:12px;margin-bottom:16px}.cards div{background:#e5f4f1;border-radius:8px;padding:12px 16px;flex:1;min-width:150px}
strong{display:block;font-size:1.4rem}svg{display:block;width:100%;height:auto}svg text{text-anchor:end;font:14px system-ui;fill:#334155}
table{border-collapse:collapse;width:100%}th,td{text-align:right;padding:.5rem .2rem;border-bottom:1px solid #e2e8f0;overflow-wrap:anywhere}th:first-child{text-align:left}
.legend{display:flex;flex-wrap:wrap;gap:1.1rem}.strategy{color:#096b66}.benchmark{color:#a34a09}code{font-size:.95em}
</style>
<main><header><h1>SMA backtest report</h1><p>Input <code>)"
        << html_text(label) << "</code> · " << result.equity.size() << " daily bars</p></header>"
        << "<section><h2>Account equity</h2><div class=\"cards\"><div>Strategy final equity<strong>"
        << display(final.equity) << "</strong></div><div>Buy-and-hold final equity<strong>"
        << display(final.benchmark_equity) << "</strong></div><div>Strategy fills<strong>"
        << result.trades.size() << "</strong></div></div><p class=\"legend\"><b class=\"strategy\">Strategy</b>"
        << "<b class=\"benchmark\">Buy and hold</b><span>Account currency, marked at each close</span></p>";
    chart(out, result.equity);
    out << "</section><section><h2>Performance</h2><table><thead><tr><th scope=\"col\">Metric</th>"
        << "<th scope=\"col\">Strategy</th><th scope=\"col\">Buy and hold</th></tr></thead><tbody>";
    for (const auto& metric : metrics) {
        out << "<tr><th scope=\"row\">" << metric.heading << "</th>";
        for (const auto* performance : {&result.strategy, &result.benchmark}) {
            const double value = (*performance).*metric.value;
            const bool show_percent = metric.percent && std::abs(value) <= std::numeric_limits<double>::max() / 100;
            out << "<td>" << display(show_percent ? 100 * value : value)
                << (show_percent ? "%" : metric.percent ? " (fraction)" : "") << "</td>";
        }
        out << "</tr>";
    }
    out << "</tbody></table></section><section><h2>Configuration and assumptions</h2>"
        << "<p>Fast / slow SMA windows: " << config.fast_window << " / " << config.slow_window
        << " closes. Initial cash: " << display(config.initial_cash) << " in account currency.</p>"
        << "<p>Fee: " << display(config.fee_bps) << " bps on fill notional. Adverse slippage: "
        << display(config.slippage_bps) << " bps on the next open. The same buy-side costs apply to the comparator entry.</p>"
        << "<p>Daily closing prices generate signals for execution at the next open. Positions are long-only "
           "and use fractional units. The final position is marked at the last close with no forced sale. "
           "The fill model uses fixed costs and has no volume-dependent fills.</p>"
        << "<p>The buy-and-hold comparator invests at the first open with the same buy-side costs, "
           "holds fractional units, and is marked at each close without a forced final sale. Risk statistics "
           "use the initial cash anchor, 252 periods per year, sample volatility, and a zero risk-free return.</p>"
        << "</section></main></html>\n";
    return out.str();
}
} // namespace

void write_analysis_report(const std::vector<PriceBar>& bars, std::size_t fast_window,
                           std::size_t slow_window, const ReportDestination& destination) {
    validate_bars(bars);
    if (fast_window == 0 || fast_window >= slow_window || slow_window > bars.size()) {
        throw std::invalid_argument("analysis requires 0 < fast window < slow window <= row count");
    }
    std::vector<double> closes;
    closes.reserve(bars.size());
    for (const auto& bar : bars) closes.push_back(bar.close);
    const auto returns = simple_returns(closes);
    const auto fast = moving_average(closes, fast_window);
    const auto slow = moving_average(closes, slow_window);
    const auto performance = compute_performance(closes, closes.front());
    auto csv = formatted();
    csv << "date,close,simple_return,sma_fast,sma_slow,cumulative_return,drawdown\n";
    double peak = closes.front();
    for (std::size_t i = 0; i < closes.size(); ++i) {
        peak = std::max(peak, closes[i]);
        csv << bars[i].date << ',' << number(closes[i]) << ',';
        if (i > 0) csv << number(returns[i - 1]);
        csv << ',';
        if (i >= fast_window - 1) csv << number(fast[i - (fast_window - 1)]);
        csv << ',';
        if (i >= slow_window - 1) csv << number(slow[i - (slow_window - 1)]);
        csv << ',' << number(closes[i] / closes.front() - 1)
            << ',' << number(1 - closes[i] / peak) << '\n';
    }
    const auto summary = summary_prefix("analyze", destination, bars.size(), {fast_window, slow_window}) +
                         ",\n  \"metrics\":" + metrics_json(performance) + "\n}\n";
    write_artifacts(destination, {{"analysis.csv", csv.str()}, {"summary.json", summary}});
}

void write_backtest_report(const BacktestResult& result, const ReportDestination& destination) {
    if (result.equity.empty()) throw std::invalid_argument("backtest result has no equity observations");
    auto trades = formatted();
    trades << "date,side,price,quantity,notional,fee,cash_after\n";
    for (const auto& row : result.trades) {
        trades << row.date << ',' << row.side << ',' << number(row.price) << ',' << number(row.quantity)
               << ',' << number(row.notional) << ',' << number(row.fee) << ',' << number(row.cash_after) << '\n';
    }
    auto equity = formatted();
    equity << "date,close,cash,quantity,equity,benchmark_equity,drawdown\n";
    for (const auto& row : result.equity) {
        equity << row.date << ',' << number(row.close) << ',' << number(row.cash) << ',' << number(row.quantity)
               << ',' << number(row.equity) << ',' << number(row.benchmark_equity) << ',' << number(row.drawdown) << '\n';
    }
    const auto& final = result.equity.back();
    auto summary = formatted();
    summary << summary_prefix("backtest", destination, result.equity.size(), result.config)
            << ",\n  \"trade_count\":" << result.trades.size()
            << ",\n  \"final_equity\":" << number(final.equity)
            << ",\n  \"benchmark_final_equity\":" << number(final.benchmark_equity)
            << ",\n  \"ending_cash\":" << number(final.cash)
            << ",\n  \"ending_quantity\":" << number(final.quantity)
            << ",\n  \"strategy\":" << metrics_json(result.strategy)
            << ",\n  \"benchmark\":" << metrics_json(result.benchmark) << "\n}\n";
    write_artifacts(destination, {{"trades.csv", trades.str()}, {"equity.csv", equity.str()},
                                  {"summary.json", summary.str()}, {"report.html", render_html(result, destination.input_label)}});
}

} // namespace quant
