#include "../overlay/mindover-recomp/native/resolve_batch_policy.h"

#include <algorithm>
#include <cassert>
#include <vector>

using native::resolve_batch::Coalesce;
using native::resolve_batch::Region;

static void CopyRegions(const std::vector<uint32_t>& source, uint32_t source_width,
                        std::vector<uint32_t>& destination, uint32_t destination_width,
                        const std::vector<Region>& regions) {
  for (const Region& region : regions) {
    for (int32_t y = 0; y < region.height; ++y) {
      for (int32_t x = 0; x < region.width; ++x) {
        destination[size_t(region.dst_y + y) * destination_width +
                    size_t(region.dst_x + x)] =
            source[size_t(region.src_y + y) * source_width + size_t(region.src_x + x)];
      }
    }
  }
}

int main() {
  std::vector<Region> out;

  // Tiling strips overlap by 32 pixels. Their union is exact and can be
  // represented as one region with the same source-to-destination mapping.
  const Region overlapping_strips[] = {
      {0, 0, 0, 0, 100, 480}, {68, 0, 68, 0, 100, 480}};
  assert(Coalesce(overlapping_strips, 2, out));
  assert(out.size() == 1);
  assert(out[0].src_x == 0 && out[0].dst_x == 0 && out[0].width == 168);
  assert(out[0].src_y == 0 && out[0].dst_y == 0 && out[0].height == 480);

  // The coalesced coverage writes byte-for-byte identical destination pixels
  // when the source is unchanged across the original consecutive resolves.
  constexpr uint32_t kWidth = 200, kHeight = 500;
  std::vector<uint32_t> source(kWidth * kHeight);
  for (size_t i = 0; i < source.size(); ++i) source[i] = uint32_t(i * 2654435761u);
  std::vector<uint32_t> original(kWidth * kHeight, 0xDEADBEEF), batched = original;
  std::vector<Region> original_regions(overlapping_strips,
                                       overlapping_strips + 2);
  CopyRegions(source, kWidth, original, kWidth, original_regions);
  CopyRegions(source, kWidth, batched, kWidth, out);
  assert(original == batched);

  // Adjacent vertical strips also become one rectangle.
  const Region vertical_strips[] = {
      {10, 0, 20, 0, 32, 240}, {10, 240, 20, 240, 32, 240}};
  assert(Coalesce(vertical_strips, 2, out));
  assert(out.size() == 1 && out[0].height == 480 && out[0].width == 32);
  assert(out[0].src_x == 10 && out[0].dst_x == 20);

  // Separate non-overlapping regions remain a multi-region transfer.
  const Region disjoint[] = {{0, 0, 0, 0, 20, 20}, {40, 40, 40, 40, 20, 20}};
  assert(Coalesce(disjoint, 2, out));
  assert(out.size() == 2);

  std::fill(original.begin(), original.end(), 0xDEADBEEF);
  std::fill(batched.begin(), batched.end(), 0xDEADBEEF);
  std::vector<Region> disjoint_regions(disjoint, disjoint + 2);
  CopyRegions(source, kWidth, original, kWidth, disjoint_regions);
  CopyRegions(source, kWidth, batched, kWidth, out);
  assert(original == batched);

  // A non-rectangular overlap cannot be safely coalesced; caller must use
  // the original ordered resolve calls.
  const Region l_shape[] = {{0, 0, 0, 0, 20, 20}, {10, 10, 10, 10, 20, 20}};
  assert(!Coalesce(l_shape, 2, out));

  // Different mappings over overlapping destination pixels are not merged.
  const Region mismatched_mapping[] = {
      {0, 0, 0, 0, 20, 20}, {10, 0, 12, 0, 20, 20}};
  assert(!Coalesce(mismatched_mapping, 2, out));

  // Invalid/empty regions never enter the batched path.
  const Region empty[] = {{0, 0, 0, 0, 0, 10}, {0, 10, 0, 10, 10, 10}};
  assert(!Coalesce(empty, 2, out));
  assert(!Coalesce(nullptr, 0, out));
  return 0;
}
