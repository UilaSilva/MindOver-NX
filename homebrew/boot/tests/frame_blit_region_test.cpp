#include "../overlay/mindover-recomp/native/frame_blit_region.h"

#include <cassert>
#include <cstdint>

int main() {
  native::frame_blit::Region region{};
  assert(native::frame_blit::FullFrameRegion(960, 720, 1920, 1080, region));
  assert(region.src_x0 == 0 && region.src_y0 == 0);
  assert(region.src_x1 == 960 && region.src_y1 == 720);
  assert(region.dst_x0 == 0 && region.dst_y0 == 0);
  assert(region.dst_x1 == 1920 && region.dst_y1 == 1080);

  assert(native::frame_blit::FullFrameRegion(640, 480, 1280, 720, region));
  assert(region.src_x1 == 640 && region.src_y1 == 480);
  assert(region.dst_x1 == 1280 && region.dst_y1 == 720);

  assert(native::frame_blit::FullFrameRegion(1920, 1080, 1280, 720, region));
  assert(region.src_x1 == 1920 && region.src_y1 == 1080);
  assert(region.dst_x1 == 1280 && region.dst_y1 == 720);

  assert(!native::frame_blit::FullFrameRegion(0, 480, 1280, 720, region));
  assert(!native::frame_blit::FullFrameRegion(640, 480, 0, 720, region));
  return 0;
}
