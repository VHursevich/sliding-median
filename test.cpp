#include "median.hpp"
#include <algorithm>
#include <cassert>
#include <random>
#include <vector>
int main() {
  std::mt19937 rng(43);
  for (int n = 1; n < 22; n++) {
    RollingMedian m(n);
    std::vector<int> a;
    for (int i = 0; i < 300; i++) {
      a.push_back(int(rng() % 11) - 5);
      auto got = m.push(a.back());
      if (i + 1 < n) {
        assert(!got);
        continue;
      }
      std::vector<int> b(a.end() - n, a.end());
      std::sort(b.begin(), b.end());
      assert(got == (b[n / 2] + b[(n - 1) / 2]) / 2.);
    }
  }
}
