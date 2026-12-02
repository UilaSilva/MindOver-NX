#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace mindover::v17 {

struct FenceWaitPlan {
  uint32_t wait_count = 0;
  size_t wait_index = 0;
  size_t retire_count = 0;
  bool wait_on_latest = false;
};

// Vulkan fences on the same queue are ordered by submission. The optimized
// plan blocks only on the final fence in the required prefix; after success,
// earlier fences in that prefix are safe to recycle as well.
constexpr FenceWaitPlan MakeFenceWaitPlan(size_t required, size_t available,
                                          bool optimize) noexcept {
  if (!required || required > available || required > std::numeric_limits<uint32_t>::max()) {
    return {};
  }
  if (optimize) {
    return {1, required - 1, required, true};
  }
  return {static_cast<uint32_t>(required), 0, required, false};
}

}  // namespace mindover::v17
