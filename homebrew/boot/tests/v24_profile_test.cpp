#include "mindover_v24_profile.h"

#include <cassert>
#include <string_view>

int main() {
  using mindover::v24::BuildProfile;

#if MINDOVER_V24_PROFILE_ID == 1
  assert(mindover::v24::kBuildProfile == BuildProfile::kOriginalNative);
  assert(mindover::v24::kUsesNativeRenderer);
  assert(!mindover::v24::kUsesExpandedGameplay);
  assert(mindover::v24::BuildProfileName() == "original-native");
  assert(mindover::v24::RendererSettingMatches("native"));
  assert(!mindover::v24::RendererSettingMatches("emulated"));
#elif MINDOVER_V24_PROFILE_ID == 2
  assert(mindover::v24::kBuildProfile == BuildProfile::kExpandedNative);
  assert(mindover::v24::kUsesNativeRenderer);
  assert(mindover::v24::kUsesExpandedGameplay);
  assert(mindover::v24::BuildProfileName() == "expanded-native");
  assert(mindover::v24::RendererSettingMatches("native"));
  assert(!mindover::v24::RendererSettingMatches("emulated"));
#elif MINDOVER_V24_PROFILE_ID == 3
  assert(mindover::v24::kBuildProfile == BuildProfile::kOriginalEmulated);
  assert(!mindover::v24::kUsesNativeRenderer);
  assert(!mindover::v24::kUsesExpandedGameplay);
  assert(mindover::v24::BuildProfileName() == "original-emulated");
  assert(!mindover::v24::RendererSettingMatches("native"));
  assert(mindover::v24::RendererSettingMatches("emulated"));
#else
#error "Test must be compiled once per supported V24 profile"
#endif

  assert(!mindover::v24::RendererSettingMatches(""));
  return 0;
}
