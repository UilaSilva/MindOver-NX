#include <cstdlib>
#include <iostream>

#include "shadow_volume_policy.h"

int main() {
  unsigned callback_count = 0;
  const bool enabled_result = mindover::graphics::RunShadowVolume(false, [&] {
    ++callback_count;
  });
  if (!enabled_result || callback_count != 1) {
    std::cerr << "shadow enabled must call the original/native draw exactly once\n";
    return EXIT_FAILURE;
  }

  const bool skipped_result = mindover::graphics::RunShadowVolume(true, [&] {
    ++callback_count;
  });
  if (skipped_result || callback_count != 1) {
    std::cerr << "shadow diagnostic skip must not call the draw callback\n";
    return EXIT_FAILURE;
  }

  std::cout << "PASS: draw path preserved; diagnostic skip suppresses only its callback\n";
  return EXIT_SUCCESS;
}
