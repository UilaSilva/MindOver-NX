#include <cassert>

#include "v26_policy.h"
#include "v26_queue_metrics.h"

int main() {
  using mindover::v26::LazySealValue;
  assert(LazySealValue(false, false));  // No explicit config: optimized default.
  assert(!LazySealValue(true, false));  // Explicit TOML false remains reversible.
  assert(LazySealValue(true, true));   // Explicit TOML true remains true.

  mindover::v26::QueueAccumulator q;
  q.Observe(100, 400);
  q.Observe(300, 200);
  assert(q.count == 2);
  assert(q.wait_total_ns == 400 && q.wait_max_ns == 300);
  assert(q.hold_total_ns == 600 && q.hold_max_ns == 400);
  return 0;
}
