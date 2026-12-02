#pragma once

namespace mindover::graphics {

// Shared policy seam for the V20 shadow-volume A/B experiment. Tests exercise
// this exact dispatch helper; they do not claim to execute Vulkan or the game.
template <typename Draw>
inline bool RunShadowVolume(bool skip, Draw&& draw) {
  if (skip) return false;
  draw();
  return true;
}

}  // namespace mindover::graphics
