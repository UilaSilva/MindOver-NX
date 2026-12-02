#pragma once

#include <cstdint>

namespace mindover::v26 {

enum class QueueOperation : uint8_t {
  kNativeSubmit,
  kXenosSparseBind,
  kXenosSubmit,
  kPresenterRefreshSeal,
  kPresenterLazySeal,
  kPresenterPaintSubmit,
  kPresenterPresent,
  kPresenterCapture,
  kCount,
};

struct QueueTiming {
  uint64_t wait_begin = 0;
  uint64_t wait_ns = 0;
  uint64_t hold_begin = 0;
  uint64_t hold_ns = 0;
  uint64_t thread_id = 0;
  uint32_t slot = UINT32_MAX;
  QueueOperation operation = QueueOperation::kNativeSubmit;
  bool enabled = false;
};

// Pure counter used by the host regression test and mirrored by the atomic
// per-thread counters in v26_queue_metrics.cpp.
struct QueueAccumulator {
  uint64_t count = 0;
  uint64_t wait_total_ns = 0;
  uint64_t wait_max_ns = 0;
  uint64_t hold_total_ns = 0;
  uint64_t hold_max_ns = 0;

  constexpr void Observe(uint64_t wait_ns, uint64_t hold_ns) {
    ++count;
    wait_total_ns += wait_ns;
    wait_max_ns = wait_ns > wait_max_ns ? wait_ns : wait_max_ns;
    hold_total_ns += hold_ns;
    hold_max_ns = hold_ns > hold_max_ns ? hold_ns : hold_max_ns;
  }
};

void SetQueueMetricsEnabled(bool enabled) noexcept;
void QueueTimingBegin(QueueTiming& timing, QueueOperation operation) noexcept;
void QueueTimingAcquired(QueueTiming& timing) noexcept;
void QueueTimingReleased(QueueTiming& timing) noexcept;
void QueueTimingFinish(QueueTiming& timing) noexcept;
void QueueMetricsLogAndReset() noexcept;

}  // namespace mindover::v26
