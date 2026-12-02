#pragma once

#include <string_view>

#ifndef MINDOVER_V24_PROFILE_ID
#define MINDOVER_V24_PROFILE_ID 1
#endif

namespace mindover::v24 {

enum class BuildProfile : int {
  kOriginalNative = 1,
  kExpandedNative = 2,
  kOriginalEmulated = 3,
};

inline constexpr BuildProfile kBuildProfile =
    static_cast<BuildProfile>(MINDOVER_V24_PROFILE_ID);
static_assert(kBuildProfile == BuildProfile::kOriginalNative ||
                  kBuildProfile == BuildProfile::kExpandedNative ||
                  kBuildProfile == BuildProfile::kOriginalEmulated,
              "MINDOVER_V24_PROFILE_ID must select a declared V24 build profile");

inline constexpr bool kUsesNativeRenderer =
    kBuildProfile != BuildProfile::kOriginalEmulated;
inline constexpr bool kUsesExpandedGameplay =
    kBuildProfile == BuildProfile::kExpandedNative;

constexpr std::string_view BuildProfileName() noexcept {
  switch (kBuildProfile) {
    case BuildProfile::kOriginalNative:
      return "original-native";
    case BuildProfile::kExpandedNative:
      return "expanded-native";
    case BuildProfile::kOriginalEmulated:
      return "original-emulated";
  }
  return "invalid";
}

constexpr std::string_view RendererName() noexcept {
  return kUsesNativeRenderer ? "native" : "emulated";
}

constexpr bool RendererSettingMatches(std::string_view setting) noexcept {
  return setting == RendererName();
}

}  // namespace mindover::v24
