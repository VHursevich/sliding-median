# Did the pump change speed?

The simulated signal jumps from 320 to 1,401 for a single reading. Later it moves into the 510s and stays there. Filtering both events the same way would erase useful information.

```sh
make
./sliding-median < pump.csv > decisions.csv
```

| Time in ms | Raw signal | Decision | Output |
| ---: | --- | --- | --- |
| 700 | 1401 | spike | 320 |
| 1000–1200 | 510, 513, 511 | step | 510, 513, 511 |
| 1800 | 0 | spike | 511 |
| 2100 | 819 | unresolved before recording gap | 819 |
| 5500 | 998 | unresolved at end of file | 998 |

## Decisions arrive in batches

[The gate](gate.hpp) computes a baseline from the previous accepted values. A reading can wait for up to two more samples under the defaults. Every emitted row retains its original timestamp.

1. During warmup, accept readings unchanged until the window fills.
2. Compute the median and median absolute deviation (MAD). Accept readings within `max(floor, scale × MAD)` of the median, including equality.
3. Hold a reading beyond the limit. If subsequent readings also exceed the limit and stay within one limit of the first pending value, they can confirm a step. Start a fresh reference window with those readings.
4. If the run breaks before confirmation, mark it as a spike and substitute the old median. Spikes never enter the reference window.
5. A gap or end of file leaves pending readings unresolved. Pass them through unchanged. A gap also clears the reference window.

A brief real event can still look like a spike. The CSV keeps both raw and filtered signals so that decisions remain reviewable. The gate assumes a locally stable baseline and a single channel.

### Tune the stream

```sh
./sliding-median 7 8 5 3 1000 < pump.csv
```

The arguments in order are odd window width (3–65,535), minimum threshold (1–65,535), integer MAD multiplier (1–1,000), confirmation length (2 through window width), and maximum gap in milliseconds. Use a CSV headed `ms,value` with strictly increasing nonnegative integer milliseconds and unsigned 16-bit readings. Larger time gaps reset the filter. Exit 2 indicates bad input. Complete earlier batches may already have been written.

[Indexed counts](histogram.hpp) support both median selection and interval counts. The smallest integer radius around the median containing a strict majority is the exact MAD for an odd window. With U = 65,536 possible values, a query costs O(log² U) and storage is O(U + window width). The stream length does not affect memory use.

### A plain rolling median

For signed integers or an even window, [median.hpp](median.hpp) provides a separate two-multiset implementation with O(log width) updates.

```cpp
#include "median.hpp"
RollingMedian filter(3);
for (int value : {2,3,98,4,5}) {
    auto median = filter.push(value);  // empty, empty, 3, 4, 5
}
```

Run `make test` with C++17 and Python 3 to compare both implementations against sorted windows and exercise delayed decisions, repeated values, counter extremes and invalid recordings.
