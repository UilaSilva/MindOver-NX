#include "../overlay/mindover-recomp/players/switch_prelaunch.h"

#include <cassert>

int main() {
  int sequence = 0;
  const bool ready = switch_prelaunch::InstallAndVerify(
      [&] { assert(sequence++ == 0); },
      [&] { assert(sequence++ == 1); return true; });
  assert(ready && sequence == 2);

  sequence = 0;
  const bool failed = switch_prelaunch::InstallAndVerify(
      [&] { assert(sequence++ == 0); },
      [&] { assert(sequence++ == 1); return false; });
  assert(!failed && sequence == 2);
  return 0;
}
