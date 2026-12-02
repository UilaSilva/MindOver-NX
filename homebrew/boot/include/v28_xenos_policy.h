#pragma once
#include <cstdint>

namespace mindover::v28 {
// Reusable only while the matching EDRAM clear remains the latest writer.
struct ClearWitness {
  const void* owner{};
  uint64_t epoch{}, submission{};
  uint32_t edram{}, coords{}, height{}, lo{}, hi{};
  bool depth{};
  bool operator==(const ClearWitness&) const = default;
};

constexpr bool CanReuseClear(const ClearWitness& previous, const ClearWitness& current) {
  return previous == current;
}

constexpr bool NoRasterWrites(bool empty_scissor, bool stencil_unchanged,
                              bool never_passes, bool colour, bool depth_write) {
  return empty_scissor || (stencil_unchanged && (never_passes || (!colour && !depth_write)));
}
}  // namespace mindover::v28