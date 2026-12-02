#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>

static float Power30(float x) {
  const float x2 = x * x;
  const float x4 = x2 * x2;
  const float x8 = x4 * x4;
  const float x16 = x8 * x8;
  return x16 * x8 * x4 * x2;
}

int main() {
  std::mt19937 rng(0x4D415857u);
  std::uniform_real_distribution<float> input(0.0f, 1.0f);
  float max_abs_error = 0.0f;
  for (uint32_t i = 0; i < 1'000'000; ++i) {
    const float x = input(rng);
    const float reference = std::pow(x, 30.0f);
    const float candidate = Power30(x);
    max_abs_error = std::max(max_abs_error, std::abs(reference - candidate));
    assert(std::abs(reference - candidate) <= 2.0e-6f);
  }
  assert(Power30(0.0f) == 0.0f);
  assert(Power30(1.0f) == 1.0f);
  std::cout << "1,000,000 inputs in [0,1] passed; max absolute error="
            << max_abs_error << "\n";
}
