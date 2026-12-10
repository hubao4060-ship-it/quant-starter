#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace quant {

/// One daily OHLCV observation.
struct PriceBar {
    std::string date; ///< Gregorian YYYY-MM-DD.
    double open; ///< Opening price.
    double high; ///< Session high.
    double low; ///< Session low.
    double close; ///< Closing price.
    std::uint64_t volume; ///< Number of units traded.
};

/// Validate chronological daily bars.
/// @param bars Observations to validate.
/// @throws std::invalid_argument If a bar or date order is invalid.
void validate_bars(const std::vector<PriceBar>& bars);

/// Read and validate OHLCV CSV.
/// @param input CSV input stream.
/// @return Validated observations in source order.
/// @throws std::invalid_argument If the header, rows or ordering are invalid.
/// @throws std::runtime_error If reading fails.
std::vector<PriceBar> read_price_csv(std::istream& input);

/// Load and validate an OHLCV file.
/// @param path Source file.
/// @return Validated observations in source order.
/// @throws std::invalid_argument If CSV data is invalid.
/// @throws std::runtime_error If opening or reading fails.
std::vector<PriceBar> load_price_csv(const std::filesystem::path& path);

} // namespace quant
