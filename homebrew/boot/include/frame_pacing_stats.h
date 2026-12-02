#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mindover::perf {

struct FramePacingSummary {
  size_t count = 0;
  double mean_ms = 0.0;
  double p50_ms = 0.0;
  double p95_ms = 0.0;
  double p99_ms = 0.0;
  double max_ms = 0.0;
  double low1_fps = 0.0;
  size_t over_33_4ms = 0;
  size_t over_45_0ms = 0;
};

inline double PercentileMs(const std::vector<uint32_t>& sorted_us, double pct) {
  if (sorted_us.empty()) return 0.0;
  const double clamped = pct < 0.0 ? 0.0 : (pct > 100.0 ? 100.0 : pct);
  const size_t idx =
      static_cast<size_t>((clamped / 100.0) * static_cast<double>(sorted_us.size() - 1) + 0.5);
  return static_cast<double>(sorted_us[std::min(idx, sorted_us.size() - 1)]) / 1000.0;
}

inline FramePacingSummary ComputeFramePacingSummary(const uint32_t* samples_us, size_t count) {
  FramePacingSummary out{};
  if (!samples_us || count == 0) return out;

  std::vector<uint32_t> sorted;
  sorted.reserve(count);
  uint64_t sum_us = 0;
  for (size_t i = 0; i < count; ++i) {
    const uint32_t us = samples_us[i];
    if (us == 0) continue;
    sorted.push_back(us);
    sum_us += us;
    if (us > 33400u) ++out.over_33_4ms;
    if (us > 45000u) ++out.over_45_0ms;
  }
  if (sorted.empty()) return out;

  std::sort(sorted.begin(), sorted.end());
  out.count = sorted.size();
  out.mean_ms = static_cast<double>(sum_us) / (static_cast<double>(out.count) * 1000.0);
  out.p50_ms = PercentileMs(sorted, 50.0);
  out.p95_ms = PercentileMs(sorted, 95.0);
  out.p99_ms = PercentileMs(sorted, 99.0);
  out.max_ms = static_cast<double>(sorted.back()) / 1000.0;

  const size_t worst_n = std::max<size_t>(1, out.count / 100);
  uint64_t worst_sum_us = 0;
  for (size_t i = out.count - worst_n; i < out.count; ++i) {
    worst_sum_us += sorted[i];
  }
  const double worst_mean_ms =
      static_cast<double>(worst_sum_us) / (static_cast<double>(worst_n) * 1000.0);
  out.low1_fps = worst_mean_ms > 0.0 ? (1000.0 / worst_mean_ms) : 0.0;
  return out;
}

template <size_t Capacity = 512>
class FramePacingTracker {
 public:
  static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

  void RecordIntervalUs(uint32_t us) noexcept {
    if (us == 0) return;
    const uint64_t idx = write_count_.fetch_add(1, std::memory_order_relaxed);
    samples_us_[idx & (Capacity - 1)].store(us, std::memory_order_relaxed);
  }

  void RecordTimestampTicks(uint64_t now_ticks, uint64_t tick_freq) noexcept {
    if (tick_freq == 0) return;
    const uint64_t prev = last_tick_.exchange(now_ticks, std::memory_order_relaxed);
    if (prev == 0 || now_ticks <= prev) return;
    const uint64_t dt_us = ((now_ticks - prev) * 1000000ULL) / tick_freq;
    const uint32_t clamped = dt_us > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(dt_us);
    RecordIntervalUs(clamped);
  }

  FramePacingSummary DrainSummary() {
    const uint64_t end = write_count_.load(std::memory_order_relaxed);
    const uint64_t prev = drain_cursor_.exchange(end, std::memory_order_relaxed);
    if (end <= prev) return {};
    const uint64_t available = end - prev;
    const size_t n = static_cast<size_t>(std::min<uint64_t>(available, Capacity));
    const uint64_t start = end - n;
    std::vector<uint32_t> tmp(n);
    for (size_t i = 0; i < n; ++i) {
      tmp[i] = samples_us_[(start + i) & (Capacity - 1)].load(std::memory_order_relaxed);
    }
    return ComputeFramePacingSummary(tmp.data(), tmp.size());
  }

 private:
  std::array<std::atomic<uint32_t>, Capacity> samples_us_{};
  std::atomic<uint64_t> last_tick_{0};
  std::atomic<uint64_t> write_count_{0};
  std::atomic<uint64_t> drain_cursor_{0};
};

}  // namespace mindover::perf
