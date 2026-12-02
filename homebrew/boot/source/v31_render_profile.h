#pragma once

#include <cstdint>

namespace mindover::v31 {

struct RenderProfile {
  int32_t height;
  int32_t anti_aliasing;
};

constexpr int32_t ClampProfile(int32_t profile) {
  return profile < 0 ? 0 : profile > 2 ? 2 : profile;
}

// Full V29 quality is the V31 default. Lower-resolution profiles remain only
// as reversible comparison modes from V30.
constexpr RenderProfile SettingsFor(int32_t profile) {
  switch (ClampProfile(profile)) {
    case 1: return {480, 0};
    case 2: return {360, 0};
    default: return {720, 1};
  }
}

}  // namespace mindover::v31
