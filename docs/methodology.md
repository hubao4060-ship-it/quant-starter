# Methodology

## Input and provenance

Use one instrument per CSV. The required header is
`date,open,high,low,close,volume`. Dates are real Gregorian calendar dates
from year 0001 through 9999, formatted as `YYYY-MM-DD`, unique and increasing.
Price fields are finite positive decimal values with
`low <= min(open, close) <= max(open, close) <= high`. Volume contains
decimal digits with range 0 through 18446744073709551615. Blank lines,
surrounding whitespace, an initial UTF-8 BOM, LF and CRLF are accepted.
Quoted single-line fields are accepted. Multiline fields are unsupported.
Dates may have gaps. Every row represents one modeled period.
The formulas for the 160 synthetic sample bars are in [data/README.md](https://github.com/hubao4060-ship-it/quant-starter/blob/main/data/README.md).

## Modeling

The fast and slow SMAs include the current close and use complete windows.
The strategy starts in cash. At a close with both SMAs, it targets a long
position when fast is strictly greater than slow and cash otherwise.
An unchanged target requires no trade. A change executes at the next open
using all available cash or the entire position. The final close cannot
generate a fill without a subsequent open.

With fee rate `f = fee_bps / 10000` and slippage `s = slippage_bps / 10000`,
the buy price is `open * (1 + s)`, and quantity is
`cash / ((1 + f) * buy_price)`. The sell price is `open * (1 - s)`,
and cash after sale is `quantity * sell_price * (1 - f)`. A fee is computed
on each fill's adjusted-price notional. Quantity may be fractional.
Close equity equals cash plus quantity times close. Open positions are
marked at the last close without a terminal liquidation fee or trade.

Buy-and-hold invests all initial cash at the first open with the same
buy-side costs, holds the resulting fractional quantity, and is marked at
each close. The comparator's entry is excluded from the strategy trade log.

## Metrics

For initial anchor E0 and n close observations E1 through En, the period
return is Et / E(t-1) - 1, including the first observation relative to the
anchor. Strategy and comparator each use initial cash as E0. Analysis
treats close prices as equity, with the first close as E0 and its first
metric return equal to zero. The first daily return cell in the CSV is blank
because the series has no preceding close.

| Field | Convention |
| --- | --- |
| `total_return` | En / E0 - 1 |
| `annualized_return` | (En / E0)^(252/n) - 1 |
| `annualized_volatility` | Sample standard deviation of period returns times sqrt(252), with zero for a single period |
| `sharpe_ratio` | Mean period return times 252 divided by annualized volatility, with zero risk-free rate and zero when volatility is zero |
| `max_drawdown` | Largest nonnegative (peak - equity) / peak, including E0 in the running peak |

Returns, volatility and drawdowns are fractions. The annualization convention
uses 252 observations per year regardless of calendar gaps. The ratio in
`sharpe_ratio` is dimensionless.

## Output schemas

- `analysis.csv` contains `date,close,simple_return,sma_fast,sma_slow,cumulative_return,drawdown`.
  Incomplete SMA windows are blank. Cumulative return uses the first close.
- `trades.csv` contains `date,side,price,quantity,notional,fee,cash_after`
  for each strategy fill. A run without fills has a header-only trade log.
- `equity.csv` contains `date,close,cash,quantity,equity,benchmark_equity,drawdown`,
  with one row per input close and drawdown for the strategy.
- Both `summary.json` variants contain `schema_version` (1), `mode`,
  `input` (display label), `row_count`, `periods_per_year`, and `config`.
  Analysis sets `fast_window` and `slow_window` and includes `metrics`.
  Backtest adds `initial_cash`, `fee_bps` and `slippage_bps` to the config.
  Its top-level results include `trade_count`, `final_equity`,
  `benchmark_final_equity`, `ending_cash`, `ending_quantity`, and
  the `strategy` and `benchmark` metric objects.
- Backtest `report.html` contains the strategy and comparator equity curves,
  metrics, parameters and the strategy fill count; individual fills are in trades.csv. It is self-contained for offline
  viewing. Display labels are escaped and numeric exports require finite values.

## Benchmark scope and limitations

Google Benchmark runs simple returns, window-20 SMA and the default backtest
at 1,000 and 100,000 observations. Backtest timing includes validation,
allocation, simulation and performance statistics. Synthetic bars and price
vectors are built outside timing. Disk I/O, CSV parsing and report generation
are outside the timed function. Optimizer barriers consume the results.
Compare Release measurements from comparable hardware and load. The workflow
records three repetitions and uses no timing pass threshold.

This educational model uses floating-point arithmetic, constant fees and
slippage, one instrument, and immediate fills at the modeled open. It omits
liquidity, market impact, corporate actions, taxes and interest. The synthetic
outcomes illustrate mechanics and carry no empirical market-performance claim.
