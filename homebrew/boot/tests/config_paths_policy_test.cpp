#include <cassert>
#include <set>
#include <string>

#include "../include/config_paths_policy.h"

int main() {
  using mindover::config::NormalizeSwitchPath;
  using mindover::config::SelectExistingOrPrimary;
  using mindover::config::SelectPreferredDirByMarker;

  assert(NormalizeSwitchPath("sdmc:/switch/mindover-nx/game") == "/switch/mindover-nx/game");
  assert(NormalizeSwitchPath("/switch/mindover-nx-boot/user") == "/switch/mindover-nx-boot/user");

  // Existing legacy installation (game/user/toml under mindover-nx-boot) is preserved seamlessly.
  {
    std::set<std::string> fs = {
        "/switch/mindover-nx-boot/game/default.xex",
        "/switch/mindover-nx-boot/user",
        "/switch/mindover-nx-boot/mindover-nx.toml",
    };
    auto has = [&](const std::string& p) { return fs.count(p) != 0; };
    assert(SelectPreferredDirByMarker("sdmc:/switch/mindover-nx/game",
                                      "sdmc:/switch/mindover-nx-boot/game",
                                      "default.xex", has) == "/switch/mindover-nx-boot/game");
    assert(SelectExistingOrPrimary("sdmc:/switch/mindover-nx/user",
                                   "sdmc:/switch/mindover-nx-boot/user",
                                   has) == "/switch/mindover-nx-boot/user");
    assert(SelectExistingOrPrimary("sdmc:/switch/mindover-nx/mindover-nx.toml",
                                   "sdmc:/switch/mindover-nx-boot/mindover-nx.toml",
                                   has) == "/switch/mindover-nx-boot/mindover-nx.toml");
  }

  // Primary installation (/switch/mindover-nx) wins when present, even if legacy also exists.
  {
    std::set<std::string> fs = {
        "/switch/mindover-nx/game/default.xex",
        "/switch/mindover-nx-boot/game/default.xex",
        "/switch/mindover-nx/mindover-nx.toml",
        "/switch/mindover-nx-boot/mindover-nx.toml",
    };
    auto has = [&](const std::string& p) { return fs.count(p) != 0; };
    assert(SelectPreferredDirByMarker("sdmc:/switch/mindover-nx/game",
                                      "sdmc:/switch/mindover-nx-boot/game",
                                      "default.xex", has) == "/switch/mindover-nx/game");
    assert(SelectExistingOrPrimary("sdmc:/switch/mindover-nx/mindover-nx.toml",
                                   "sdmc:/switch/mindover-nx-boot/mindover-nx.toml",
                                   has) == "/switch/mindover-nx/mindover-nx.toml");
  }

  // Fresh install defaults to /switch/mindover-nx.
  {
    auto none = [](const std::string&) { return false; };
    assert(SelectPreferredDirByMarker("sdmc:/switch/mindover-nx/game",
                                      "sdmc:/switch/mindover-nx-boot/game",
                                      "default.xex", none) == "/switch/mindover-nx/game");
  }
  return 0;
}
