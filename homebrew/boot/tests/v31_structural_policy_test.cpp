#include "../overlay/mindover-recomp/native/pddi_authority_policy.h"
#include "../source/v31_render_profile.h"

#include <cassert>

int main() {
  using mindover::v31::ClampProfile;
  using mindover::v31::CaptureResolveRect;
  using mindover::v31::ResolveRect;
  using mindover::v31::ResolveFlagsSupported;
  using mindover::v31::SettingsFor;
  using mindover::v31::ShouldSuppressEmulatedCommand;

  assert(ClampProfile(-1) == 0);
  assert(ClampProfile(0) == 0);
  assert(ClampProfile(1) == 1);
  assert(ClampProfile(2) == 2);
  assert(ClampProfile(3) == 2);

  const auto v29 = SettingsFor(0);
  assert(v29.height == 720 && v29.anti_aliasing == 1);
  const auto v30_balanced = SettingsFor(1);
  assert(v30_balanced.height == 480 && v30_balanced.anti_aliasing == 0);
  const auto v30_maximum = SettingsFor(2);
  assert(v30_maximum.height == 360 && v30_maximum.anti_aliasing == 0);

  assert(ShouldSuppressEmulatedCommand(true, true, true, true, false, false, false));
  assert(!ShouldSuppressEmulatedCommand(false, true, true, true, false, false, false));
  assert(!ShouldSuppressEmulatedCommand(true, false, true, true, false, false, false));
  assert(!ShouldSuppressEmulatedCommand(true, true, false, true, false, false, false));
  assert(!ShouldSuppressEmulatedCommand(true, true, true, false, false, false, false));
  assert(!ShouldSuppressEmulatedCommand(true, true, true, true, true, false, false));
  assert(!ShouldSuppressEmulatedCommand(true, true, true, true, false, true, false));
  assert(!ShouldSuppressEmulatedCommand(true, true, true, true, false, false, true));

  assert(ResolveFlagsSupported(0));
  assert(ResolveFlagsSupported(0x4));        // depth
  assert(ResolveFlagsSupported(0x10));       // sample selection
  assert(ResolveFlagsSupported(0x100));      // post-resolve colour clear
  assert(ResolveFlagsSupported(0x204));      // depth resolve + depth clear
  assert(!ResolveFlagsSupported(0x1));       // render target 1
  assert(!ResolveFlagsSupported(0x2));       // render target 2
  assert(!ResolveFlagsSupported(0x8));       // unknown flag
  assert(!ResolveFlagsSupported(0x400));     // unknown flag

  // Resolve-only clear retains its rectangle even if no copy command exists.
  const ResolveRect resolve_only_rect = CaptureResolveRect(true, 12, 34, 56, 78);
  assert(resolve_only_rect.x0 == 12 && resolve_only_rect.y0 == 34 &&
         resolve_only_rect.x1 == 56 && resolve_only_rect.y1 == 78);
  const ResolveRect no_rect = CaptureResolveRect(false, 99, 99, 99, 99);
  assert(no_rect.x0 == 0 && no_rect.y0 == 0 && no_rect.x1 == 0 && no_rect.y1 == 0);
}
