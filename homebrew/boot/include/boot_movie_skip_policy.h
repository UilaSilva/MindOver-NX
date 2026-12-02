#pragma once

#include <cstdint>

namespace mindover::boot {

// These are the exit values documented for the original frontend fight tree.
inline constexpr uint32_t kExitRadicalSkip = 49;
inline constexpr uint32_t kExitPlayMovie = 50;
inline constexpr uint32_t kExitLeaveMovieState = 52;

constexpr bool ShouldCompleteBootMovieSequence(bool enabled) {
  return enabled;
}

constexpr uint32_t SelectPostBootExit(uint32_t original_exit, bool enabled) {
  if (enabled && (original_exit == kExitRadicalSkip || original_exit == kExitPlayMovie)) {
    return kExitLeaveMovieState;
  }
  return original_exit;
}

}  // namespace mindover::boot
