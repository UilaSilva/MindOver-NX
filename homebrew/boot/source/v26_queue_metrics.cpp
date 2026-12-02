#include "v26_queue_metrics.h"

#include <array>
#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>

#include <rex/logging.h>

#if defined(REX_PLATFORM_SWITCH) && REX_PLATFORM_SWITCH
extern "C" {
#include <switch/result.h>
#include <switch/types.h>
#include <switch/kernel/svc.h>
}
#endif

namespace mindover::v26 {
namespace {

constexpr uint32_t kThreadSlots = 32;
constexpr uint32_t kOverflowSlot = kThreadSlots - 1;
constexpr size_t kOperationCount = static_cast<size_t>(QueueOperation::kCount);

struct AtomicAccumulator {
  std::atomic<uint64_t> count{0};
  std::atomic<uint64_t> wait_total_ns{0};
  std::atomic<uint64_t> wait_max_ns{0};
  std::atomic<uint64_t> hold_total_ns{0};
  std::atomic<uint64_t> hold_max_ns{0};
};

struct ThreadSlot {
  std::atomic<uint64_t> thread_id{0};
  std::array<AtomicAccumulator, kOperationCount> operations;
};

std::atomic<bool> g_enabled{false};
std::array<ThreadSlot, kThreadSlots> g_slots;
thread_local uint64_t g_cached_thread_id = 0;
thread_local uint32_t g_cached_slot = UINT32_MAX;

uint64_t NowNs() noexcept {
  return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                   std::chrono::steady_clock::now().time_since_epoch())
                                   .count());
}

uint64_t CurrentThreadId() noexcept {
#if defined(REX_PLATFORM_SWITCH) && REX_PLATFORM_SWITCH
  u64 switch_thread_id = 0;
  if (R_SUCCEEDED(svcGetThreadId(&switch_thread_id, CUR_THREAD_HANDLE)) &&
      switch_thread_id != 0) {
    return switch_thread_id;
  }
#endif
  uint64_t id = static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
  return id ? id : 1;
}

uint32_t FindThreadSlot(uint64_t id) noexcept {
  if (g_cached_thread_id == id && g_cached_slot < kOverflowSlot) {
    return g_cached_slot;
  }
  for (uint32_t i = 0; i < kOverflowSlot; ++i) {
    uint64_t current = g_slots[i].thread_id.load(std::memory_order_relaxed);
    if (current == id) {
      g_cached_thread_id = id;
      g_cached_slot = i;
      return i;
    }
    if (current == 0 && g_slots[i].thread_id.compare_exchange_strong(
                            current, id, std::memory_order_relaxed,
                            std::memory_order_relaxed)) {
      g_cached_thread_id = id;
      g_cached_slot = i;
      return i;
    }
  }
  g_slots[kOverflowSlot].thread_id.store(UINT64_MAX, std::memory_order_relaxed);
  g_cached_thread_id = id;
  g_cached_slot = kOverflowSlot;
  return kOverflowSlot;
}

void AtomicMax(std::atomic<uint64_t>& target, uint64_t value) noexcept {
  uint64_t current = target.load(std::memory_order_relaxed);
  while (current < value && !target.compare_exchange_weak(
                                current, value, std::memory_order_relaxed,
                                std::memory_order_relaxed)) {}
}

const char* OperationName(QueueOperation operation) noexcept {
  switch (operation) {
    case QueueOperation::kNativeSubmit: return "native-submit";
    case QueueOperation::kXenosSparseBind: return "xenos-sparse-bind";
    case QueueOperation::kXenosSubmit: return "xenos-submit";
    case QueueOperation::kPresenterRefreshSeal: return "presenter-refresh-seal";
    case QueueOperation::kPresenterLazySeal: return "presenter-lazy-seal";
    case QueueOperation::kPresenterPaintSubmit: return "presenter-paint-submit";
    case QueueOperation::kPresenterPresent: return "presenter-present";
    case QueueOperation::kPresenterCapture: return "presenter-capture";
    case QueueOperation::kCount: break;
  }
  return "unknown";
}

}  // namespace

void SetQueueMetricsEnabled(bool enabled) noexcept {
  g_enabled.store(enabled, std::memory_order_relaxed);
}

void QueueTimingBegin(QueueTiming& timing, QueueOperation operation) noexcept {
  timing = {};
  timing.operation = operation;
  if (!g_enabled.load(std::memory_order_relaxed)) {
    return;
  }
  timing.enabled = true;
  timing.thread_id = g_cached_thread_id;
  timing.slot = g_cached_slot;
  if (!timing.thread_id || timing.slot >= kThreadSlots) {
    timing.thread_id = CurrentThreadId();
    timing.slot = FindThreadSlot(timing.thread_id);
  }
  timing.wait_begin = NowNs();
}

void QueueTimingAcquired(QueueTiming& timing) noexcept {
  if (!timing.enabled) return;
  const uint64_t now = NowNs();
  timing.wait_ns = now >= timing.wait_begin ? now - timing.wait_begin : 0;
  timing.hold_begin = now;
}

void QueueTimingReleased(QueueTiming& timing) noexcept {
  if (!timing.enabled) return;
  const uint64_t now = NowNs();
  timing.hold_ns = now >= timing.hold_begin ? now - timing.hold_begin : 0;
}

void QueueTimingFinish(QueueTiming& timing) noexcept {
  if (!timing.enabled || timing.slot >= kThreadSlots ||
      static_cast<size_t>(timing.operation) >= kOperationCount) {
    return;
  }
  AtomicAccumulator& out = g_slots[timing.slot].operations[static_cast<size_t>(timing.operation)];
  out.count.fetch_add(1, std::memory_order_relaxed);
  out.wait_total_ns.fetch_add(timing.wait_ns, std::memory_order_relaxed);
  AtomicMax(out.wait_max_ns, timing.wait_ns);
  out.hold_total_ns.fetch_add(timing.hold_ns, std::memory_order_relaxed);
  AtomicMax(out.hold_max_ns, timing.hold_ns);
  timing.enabled = false;
}

void QueueMetricsLogAndReset() noexcept {
  if (!g_enabled.load(std::memory_order_relaxed)) return;
  for (uint32_t thread = 0; thread < kThreadSlots; ++thread) {
    const uint64_t id = g_slots[thread].thread_id.load(std::memory_order_relaxed);
    if (!id) continue;
    for (size_t op = 0; op < kOperationCount; ++op) {
      AtomicAccumulator& source = g_slots[thread].operations[op];
      const uint64_t count = source.count.exchange(0, std::memory_order_relaxed);
      const uint64_t wait_total = source.wait_total_ns.exchange(0, std::memory_order_relaxed);
      const uint64_t wait_max = source.wait_max_ns.exchange(0, std::memory_order_relaxed);
      const uint64_t hold_total = source.hold_total_ns.exchange(0, std::memory_order_relaxed);
      const uint64_t hold_max = source.hold_max_ns.exchange(0, std::memory_order_relaxed);
      if (!count) continue;
      REXLOG_INFO("V26 queue timing: {} thread={} n={} wait avg/max={:.2f}/{:.2f} us "
                  "hold avg/max={:.2f}/{:.2f} us",
                  OperationName(static_cast<QueueOperation>(op)),
                  id == UINT64_MAX ? "overflow" : std::to_string(id), count,
                  double(wait_total) / double(count) / 1000.0, double(wait_max) / 1000.0,
                  double(hold_total) / double(count) / 1000.0, double(hold_max) / 1000.0);
    }
  }
}

}  // namespace mindover::v26
