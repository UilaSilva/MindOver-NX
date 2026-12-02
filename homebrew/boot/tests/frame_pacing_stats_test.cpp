#include <cassert>
#include <cmath>
#include <cstdint>

#include "../include/frame_pacing_stats.h"

int main() {
  // 100 synthetic frames: 94 frames at 33.3 ms (33300 us), 4 at 40 ms, 2 at 60 ms.
  mindover::perf::FramePacingTracker<256> tracker;
  constexpr uint64_t kFreq = 19200000ULL;
  uint64_t tick = kFreq;
  tracker.RecordTimestampTicks(tick, kFreq);

  for (int i = 0; i < 94; ++i) {
    tick += (33300ULL * kFreq) / 1000000ULL;
    tracker.RecordTimestampTicks(tick, kFreq);
  }
  for (int i = 0; i < 4; ++i) {
    tick += (40000ULL * kFreq) / 1000000ULL;
    tracker.RecordTimestampTicks(tick, kFreq);
  }
  for (int i = 0; i < 2; ++i) {
    tick += (60000ULL * kFreq) / 1000000ULL;
    tracker.RecordTimestampTicks(tick, kFreq);
  }

  const auto summary = tracker.DrainSummary();
  assert(summary.count == 100);
  assert(std::abs(summary.p50_ms - 33.3) < 0.05);
  assert(std::abs(summary.p95_ms - 40.0) < 0.05);
  assert(std::abs(summary.p99_ms - 60.0) < 0.05);
  assert(std::abs(summary.max_ms - 60.0) < 0.05);
  assert(summary.over_33_4ms == 6);
  assert(summary.over_45_0ms == 2);
  assert(std::abs(summary.low1_fps - (1000.0 / 60.0)) < 0.05);

  // Draining again with no new frames yields zeroed summary.
  const auto empty = tracker.DrainSummary();
  assert(empty.count == 0);
  return 0;
}
