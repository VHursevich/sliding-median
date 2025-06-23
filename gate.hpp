#pragma once
#include "histogram.hpp"
#include <cstdint>
#include <cstdlib>

struct Settings {
  int width = 7, floor = 8, scale = 5, confirm = 3;
  std::int64_t gap_ms = 1000;
};
struct Sample {
  std::int64_t ms;
  int raw;
};
enum class Label { Warmup, Stable, Spike, Step, Unresolved };
struct Decision {
  Sample sample;
  int center, mad, limit;
  Label label;
  int filtered;
};

class Gate {
  Settings cfg;
  Samples history;
  std::vector<Sample> pending;
  std::int64_t last = -1;
  int center = 0, mad = 0, limit = 0;
  void release(Label label, std::vector<Decision> &batch) {
    for (auto s : pending)
      batch.push_back({s, center, mad, limit, label,
                       label == Label::Spike ? center : s.raw});
    pending.clear();
  }

public:
  explicit Gate(Settings settings) : cfg(settings), history(cfg.width) {
    if (cfg.floor < 1 || cfg.floor > 65535 || cfg.scale < 1 ||
        cfg.scale > 1000 || cfg.confirm < 2 || cfg.confirm > cfg.width ||
        cfg.gap_ms <= 0)
      throw std::invalid_argument(
          "invalid threshold, confirmation count or gap");
  }
  std::vector<Decision> push(Sample s) {
    if (s.ms <= last || s.raw < 0 || s.raw > 65535)
      throw std::invalid_argument(
          "use increasing nonnegative times and unsigned 16-bit values");
    std::vector<Decision> batch;
    if (last >= 0 && s.ms - last > cfg.gap_ms) {
      release(Label::Unresolved, batch);
      history.clear();
    }
    last = s.ms;
    if (!history.ready()) {
      history.push(s.raw);
      batch.push_back({s, 0, 0, 0, Label::Warmup, s.raw});
      return batch;
    }
    center = history.median();
    mad = history.mad(center);
    limit = std::max(cfg.floor, cfg.scale * mad);
    if (std::abs(s.raw - center) <= limit) {
      release(Label::Spike, batch);
      history.push(s.raw);
      batch.push_back({s, center, mad, limit, Label::Stable, s.raw});
      return batch;
    }
    if (!pending.empty() && std::abs(s.raw - pending.front().raw) > limit)
      release(Label::Spike, batch);
    pending.push_back(s);
    if (int(pending.size()) == cfg.confirm) {
      history.clear();
      for (auto entry : pending)
        history.push(entry.raw);
      release(Label::Step, batch);
    }
    return batch;
  }
  std::vector<Decision> finish() {
    std::vector<Decision> batch;
    release(Label::Unresolved, batch);
    return batch;
  }
};
