#pragma once
#include <algorithm>
#include <deque>
#include <stdexcept>
#include <vector>

// Indexed counts for a 16-bit channel. Values are zero-based, while the
// Fenwick nodes use one-based indexing internally.
class Samples {
  static constexpr int bins = 65536;
  std::vector<int> counts = std::vector<int>(bins + 1);
  std::deque<int> recent;
  int width;
  void add(int v, int d) {
    for (int k = v + 1; k <= bins; k += k & -k)
      counts[k] += d;
  }
  int before(int boundary) const {
    int sum = 0;
    for (int k = std::clamp(boundary, 0, bins); k; k -= k & -k)
      sum += counts[k];
    return sum;
  }

public:
  explicit Samples(int n) : width(n) {
    if (n < 3 || n >= bins || !(n % 2))
      throw std::invalid_argument("width must be odd and in [3,65535]");
  }
  void clear() {
    for (int v : recent)
      add(v, -1);
    recent.clear();
  }
  void push(int value) {
    if (value < 0 || value >= bins)
      throw std::invalid_argument("reading outside unsigned 16-bit range");
    add(value, 1);
    recent.push_back(value);
    if (int(recent.size()) > width) {
      add(recent.front(), -1);
      recent.pop_front();
    }
  }
  bool ready() const { return int(recent.size()) == width; }
  int median() const {
    if (!ready())
      throw std::logic_error("incomplete sample window");
    int skip = width / 2, index = 0;
    for (int step = bins; step; step /= 2) {
      int next = index + step;
      if (next <= bins && counts[next] <= skip) {
        skip -= counts[next];
        index = next;
      }
    }
    return index;
  }
  int mad(int center) const {
    if (!ready() || center < 0 || center >= bins)
      throw std::logic_error("invalid reference window");
    // Find the narrowest interval centered at the median containing a
    // strict majority. Its radius is the median absolute deviation.
    int lo = -1, hi = std::max(center, bins - 1 - center);
    while (hi - lo > 1) {
      int d = (hi + lo) / 2;
      if (before(center + d + 1) - before(center - d) > width / 2)
        hi = d;
      else
        lo = d;
    }
    return hi;
  }
};
