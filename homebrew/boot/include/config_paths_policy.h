#pragma once

#include <string>
#include <string_view>

namespace mindover::config {

inline std::string NormalizeSwitchPath(std::string_view raw) {
  constexpr std::string_view kSdmcPrefix = "sdmc:/";
  if (raw.starts_with(kSdmcPrefix)) {
    return std::string(raw.substr(kSdmcPrefix.size() - 1));
  }
  return std::string(raw);
}

template <typename ExistsFn>
std::string SelectExistingOrPrimary(std::string_view primary, std::string_view legacy,
                                    ExistsFn&& exists_fn) {
  const std::string primary_norm = NormalizeSwitchPath(primary);
  const std::string legacy_norm = NormalizeSwitchPath(legacy);
  if (exists_fn(primary_norm)) return primary_norm;
  if (exists_fn(legacy_norm)) return legacy_norm;
  return primary_norm;
}

template <typename ExistsFn>
std::string SelectPreferredDirByMarker(std::string_view primary_dir, std::string_view legacy_dir,
                                       std::string_view marker_rel, ExistsFn&& exists_fn) {
  const std::string primary_norm = NormalizeSwitchPath(primary_dir);
  const std::string legacy_norm = NormalizeSwitchPath(legacy_dir);
  const std::string marker_suffix =
      marker_rel.empty() ? std::string() : ("/" + std::string(marker_rel));
  if (exists_fn(primary_norm + marker_suffix)) return primary_norm;
  if (exists_fn(legacy_norm + marker_suffix)) return legacy_norm;
  return primary_norm;
}

}  // namespace mindover::config
