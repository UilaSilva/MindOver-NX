#pragma once

#include <cstdint>

namespace mindover::v30 {

struct FpsProfile {
  int32_t render_height;
  int32_t anti_aliasing;
};

constexpr int32_t ClampProfile(int32_t profile) {
  return profile < 0 ? 0 : profile > 2 ? 2 : profile;
}

// The native renderer scales every target and resolve from the guest's 720p
// baseline. Profile 0 intentionally trades image sharpness for the strongest
// fill-rate reduction; profile 2 is the V29 comparison baseline.
constexpr FpsProfile SettingsFor(int32_t profile) {
  switch (ClampProfile(profile)) {
    case 0: return {360, 0};  // half linear resolution, no MSAA
    case 1: return {480, 0};  // two-thirds linear resolution, no MSAA
    default: return {720, 1}; // V29 baseline resolution and original 2x MSAA
  }
}

constexpr int32_t ApplyIfDefault(int32_t current, int32_t requested, bool is_default) {
  return is_default ? requested : current;
}

}  // namespace mindover::v30
