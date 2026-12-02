#include <cassert>
#include <cstdint>

#include "v17_fence_policy.h"

int main() {
  using mindover::v17::MakeFenceWaitPlan;

  const auto empty = MakeFenceWaitPlan(0, 3, true);
  assert(empty.wait_count == 0 && empty.retire_count == 0 && !empty.wait_on_latest);

  const auto one = MakeFenceWaitPlan(1, 3, true);
  assert(one.wait_count == 1 && one.wait_index == 0 && one.retire_count == 1 &&
         one.wait_on_latest);

  const auto latest = MakeFenceWaitPlan(3, 4, true);
  assert(latest.wait_count == 1 && latest.wait_index == 2 && latest.retire_count == 3 &&
         latest.wait_on_latest);

  const auto compatibility = MakeFenceWaitPlan(3, 4, false);
  assert(compatibility.wait_count == 3 && compatibility.wait_index == 0 &&
         compatibility.retire_count == 3 && !compatibility.wait_on_latest);

  const auto invalid_prefix = MakeFenceWaitPlan(5, 4, true);
  assert(invalid_prefix.wait_count == 0 && invalid_prefix.retire_count == 0 &&
         !invalid_prefix.wait_on_latest);

  return 0;
}
