#include "quant/data.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace quant {
namespace {

bool is_space(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\v' || ch == '\f';
}

std::string_view trim(std::string_view text) {
    while (!text.empty() && is_space(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && is_space(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

[[noreturn]] void invalid_line(std::size_t line, const std::string& reason) {
    throw std::invalid_argument("line " + std::to_string(line) + ": " + reason);
}

std::array<std::string, 6> parse_row(std::string_view row, std::size_t line) {
    std::array<std::string, 6> fields;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        row = trim(row);
        if (!row.empty() && row.front() == '"') {
            row.remove_prefix(1);
            for (;;) {
                const auto quote = row.find('"');
                if (quote == std::string_view::npos) {
                    invalid_line(line, "unterminated quoted field; multiline fields are unsupported");
                }
                fields[i].append(row.substr(0, quote));
                row.remove_prefix(quote + 1);
                if (row.empty() || row.front() != '"') {
                    break;
                }
                fields[i] += '"';
                row.remove_prefix(1);
            }
            row = trim(row);
        } else {
            const auto separator = row.find(',');
            const auto value = trim(row.substr(0, separator));
            if (value.find('"') != std::string_view::npos) {
                invalid_line(line, "unexpected quote in unquoted field");
            }
            fields[i] = value;
            row.remove_prefix(separator == std::string_view::npos ? row.size() : separator);
        }
        if (i == fields.size() - 1) {
            if (!row.empty()) {
                invalid_line(line, "expected exactly six fields");
            }
        } else {
            if (row.empty() || row.front() != ',') {
                invalid_line(line, "expected comma and six fields");
            }
            row.remove_prefix(1);
        }
    }
    return fields;
}

bool is_digit(char ch) {
    return ch >= '0' && ch <= '9';
}

int decimal(std::string_view value) {
    int number = 0;
    for (const char ch : value) {
        number = number * 10 + (ch - '0');
    }
    return number;
}

bool is_date(std::string_view date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    const auto year_text = date.substr(0, 4);
    const auto month_text = date.substr(5, 2);
    const auto day_text = date.substr(8, 2);
    for (const auto part : {year_text, month_text, day_text}) {
        if (!std::all_of(part.begin(), part.end(), is_digit)) {
            return false;
        }
    }
    const auto year = decimal(year_text);
    const auto month = decimal(month_text);
    const auto day = decimal(day_text);
    if (year == 0 || month < 1 || month > 12 || day < 1) {
        return false;
    }
    constexpr int month_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return day <= month_days[month - 1] + (month == 2 && leap);
}

bool positive_price(double price) {
    return std::isfinite(price) && price > 0;
}

void validate_bar(const PriceBar& bar, std::string_view previous_date, std::size_t line) {
    if (!is_date(bar.date)) {
        invalid_line(line, "expected a real Gregorian date in YYYY-MM-DD format");
    }
    if (bar.date <= previous_date) {
        invalid_line(line, "dates must be strictly increasing");
    }
    if (!positive_price(bar.open) || !positive_price(bar.high) ||
        !positive_price(bar.low) || !positive_price(bar.close)) {
        invalid_line(line, "prices must be finite and positive");
    }
    if (bar.low > std::min(bar.open, bar.close) || bar.high < std::max(bar.open, bar.close)) {
        invalid_line(line, "low and high must bound open and close");
    }
}

double parse_price(std::string_view text, const char* field, std::size_t line) {
    text = trim(text);
    if (!text.empty() && text.front() == '+') {
        text.remove_prefix(1);
    }
    double price = 0;
    const auto end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, price);
    if (parsed.ec != std::errc{} || parsed.ptr != end || !positive_price(price)) {
        invalid_line(line, std::string(field) + " must be a finite positive number");
    }
    return price;
}

std::uint64_t parse_volume(std::string_view text, std::size_t line) {
    text = trim(text);
    std::uint64_t volume = 0;
    const auto end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, volume);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
        invalid_line(line, "volume must be a nonnegative uint64 integer");
    }
    return volume;
}

bool read_line(std::istream& input, std::string& row, std::size_t line) {
    row.clear();
    try {
        if (std::getline(input, row)) {
            return true;
        }
    } catch (const std::ios_base::failure&) {
        if (input.eof() && !input.bad()) {
            return !row.empty();
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("line " + std::to_string(line) + ": unable to read CSV input");
    }
    return false;
}

} // namespace

void validate_bars(const std::vector<PriceBar>& bars) {
    std::string_view previous_date;
    for (std::size_t i = 0; i < bars.size(); ++i) {
        validate_bar(bars[i], previous_date, i + 1);
        previous_date = bars[i].date;
    }
}

std::vector<PriceBar> read_price_csv(std::istream& input) {
    const std::array<std::string, 6> header = {"date", "open", "high", "low", "close", "volume"};
    std::vector<PriceBar> bars;
    std::string row;
    bool has_header = false;
    std::size_t line = 1;
    for (; read_line(input, row, line); ++line) {
        std::string_view text = row;
        if (line == 1 && text.substr(0, 3) == "\xEF\xBB\xBF") {
            text.remove_prefix(3);
        }
        if (trim(text).empty()) {
            continue;
        }
        const auto fields = parse_row(text, line);
        if (!has_header) {
            for (std::size_t i = 0; i < fields.size(); ++i) {
                if (trim(fields[i]) != header[i]) {
                    invalid_line(line, "expected CSV header date,open,high,low,close,volume");
                }
            }
            has_header = true;
            continue;
        }
        PriceBar bar{std::string(trim(fields[0])),
                     parse_price(fields[1], "open", line),
                     parse_price(fields[2], "high", line),
                     parse_price(fields[3], "low", line),
                     parse_price(fields[4], "close", line),
                     parse_volume(fields[5], line)};
        validate_bar(bar, bars.empty() ? std::string_view{} : bars.back().date, line);
        bars.push_back(std::move(bar));
    }
    if (!has_header) {
        invalid_line(line, "missing CSV header");
    }
    return bars;
}

std::vector<PriceBar> load_price_csv(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("unable to open CSV input: " + path.u8string());
    }
    return read_price_csv(input);
}

} // namespace quant
