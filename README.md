# Median of the last N readings

For a width of three the samples `2 3 98 4 5` produce `3 4 5` once the window fills. A single spike never reaches the output.

```cpp
#include "median.hpp"
RollingMedian filter(3);
for (int value : {2,3,98,4,5}) {
    auto median = filter.push(value);  // empty during warmup
}
```

The two multisets split at the median. Expiration removes one occurrence. Even windows average the middle pair in double precision. Updates take logarithmic time in the width.

To compare against sorting every window, run `g++ -std=c++17 -Wall -Wextra -pedantic test.cpp -o check && ./check`.
