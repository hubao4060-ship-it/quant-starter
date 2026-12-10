# Synthetic daily OHLCV data

sample_prices.csv contains 160 consecutive calendar dates beginning 2024-01-01.
All observations are synthetic and intended for reproducing the classroom examples.

For zero-based index i, the close in cents is
10000 + 9*i + 27*(18 - abs((i % 36) - 18)) + 6*((i % 7) - 3).
The open is the previous close plus 3*((i % 5) - 2) cents, using 10000
as the previous close for the first row. The high is 15 + (i % 9) cents
above the larger of the open and close. The low is 14 + (i % 7) cents
below the smaller of the two. Volume is 5000 + ((379*i) % 3500) units.

The five-observation fixture in tests/fixtures/hand_check.csv is synthetic
and uses simple prices for independently checking fill timing and holdings.
