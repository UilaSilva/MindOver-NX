#include "../source/v30_fps_profile.h"

#include <cassert>

int main() {
  using mindover::v30::ApplyIfDefault;
  using mindover::v30::ClampProfile;
  using mindover::v30::SettingsFor;

  assert(ClampProfile(-1) == 0);
  assert(ClampProfile(0) == 0);
  assert(ClampProfile(1) == 1);
  assert(ClampProfile(2) == 2);
  assert(ClampProfile(3) == 2);

  const auto performance = SettingsFor(0);
  assert(performance.render_height == 360 && performance.anti_aliasing == 0);
  const auto balanced = SettingsFor(1);
  assert(balanced.render_height == 480 && balanced.anti_aliasing == 0);
  const auto reference = SettingsFor(2);
  assert(reference.render_height == 720 && reference.anti_aliasing == 1);

  assert(ApplyIfDefault(1080, performance.render_height, true) == 360);
  assert(ApplyIfDefault(900, performance.render_height, false) == 900);
  assert(ApplyIfDefault(3, performance.anti_aliasing, false) == 3);
}
