#pragma once
#include <deque>
#include <optional>
#include <set>
#include <stdexcept>
class RollingMedian {
  std::multiset<int> lo, hi;
  std::deque<int> queue;
  std::size_t width;
  void balance() {
    while (lo.size() > hi.size() + 1) {
      auto it = std::prev(lo.end());
      hi.insert(*it);
      lo.erase(it);
    }
    while (lo.size() < hi.size()) {
      auto it = hi.begin();
      lo.insert(*it);
      hi.erase(it);
    }
  }

public:
  explicit RollingMedian(std::size_t n) : width(n) {
    if (!n)
      throw std::invalid_argument("empty window");
  }
  std::optional<double> push(int x) {
    queue.push_back(x);
    if (lo.empty() || x <= *lo.rbegin())
      lo.insert(x);
    else
      hi.insert(x);
    if (queue.size() > width) {
      int y = queue.front();
      queue.pop_front();
      auto it = lo.find(y);
      if (it != lo.end())
        lo.erase(it);
      else
        hi.erase(hi.find(y));
    }
    balance();
    if (queue.size() < width)
      return std::nullopt;
    if (width % 2)
      return *lo.rbegin();
    return (double(*lo.rbegin()) + *hi.begin()) / 2;
  }
};
