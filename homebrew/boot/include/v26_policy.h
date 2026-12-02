#pragma once

namespace mindover::v26 {

// Default-on only when no user, TOML, or environment value was supplied.
constexpr bool LazySealValue(bool has_explicit_value, bool explicit_value) noexcept {
  return has_explicit_value ? explicit_value : true;
}

}  // namespace mindover::v26
