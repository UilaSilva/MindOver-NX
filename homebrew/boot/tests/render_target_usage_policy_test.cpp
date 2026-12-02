#include "../overlay/mindover-recomp/native/render_target_usage_policy.h"

#include <cassert>

int main() {
  using native::SurfaceImageUsage;

  const auto depth_1x = SurfaceImageUsage(true, false);
  assert(depth_1x.transfer_source);
  assert(!depth_1x.transfer_destination);
  assert(!depth_1x.colour_attachment);
  assert(depth_1x.depth_stencil_attachment);
  assert(depth_1x.sampled);

  const auto depth_msaa = SurfaceImageUsage(true, true);
  assert(!depth_msaa.transfer_source);
  assert(!depth_msaa.transfer_destination);
  assert(!depth_msaa.colour_attachment);
  assert(depth_msaa.depth_stencil_attachment);
  assert(depth_msaa.sampled);

  const auto colour_1x = SurfaceImageUsage(false, false);
  assert(colour_1x.transfer_source && colour_1x.transfer_destination);
  assert(colour_1x.colour_attachment && !colour_1x.depth_stencil_attachment);
  assert(colour_1x.sampled);

  const auto colour_msaa = SurfaceImageUsage(false, true);
  assert(colour_msaa.transfer_source && colour_msaa.transfer_destination);
  assert(colour_msaa.colour_attachment && !colour_msaa.depth_stencil_attachment);
  assert(!colour_msaa.sampled);
}
