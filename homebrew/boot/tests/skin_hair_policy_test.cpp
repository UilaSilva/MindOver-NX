#include "../overlay/mindover-recomp/players/skin_hair_policy.h"

#include <cassert>
#include <cstring>

using namespace mindover::skin_hair;

int main() {
  assert(std::strcmp(TextureForSkin(1), "crash_fur_blue.tga") == 0);
  assert(std::strcmp(TextureForSkin(2), "crash_fur_purple.tga") == 0);
  assert(std::strcmp(TextureForSkin(3), "crash_fur_green.tga") == 0);
  assert(std::strcmp(HairTextureForSkin(0), "crash_fur_color.tga") == 0);
  assert(IsSupportedSkin(0));
  assert(IsSupportedSkin(3));
  assert(!IsSupportedSkin(4));
  assert(TextureForSkin(0) == nullptr);
  assert(TextureForSkin(4) == nullptr);
  assert(SkinForPlayer(true, 2) == 2);
  assert(SkinForPlayer(true, 0) == 0);
  assert(SkinForPlayer(false, 2) == 0);
  assert(SkinForPreview(true, 3) == 3);
  assert(SkinForPreview(false, 3) == 0);
  assert(SkinForPreview(true, 4) == 0);
  assert(MayTouchMaterial(2, true, false));
  assert(MayTouchMaterial(2, false, true));
  assert(!MayTouchMaterial(2, false, false));
  assert(!MayTouchMaterial(8, true, true));
  assert(IsKnownHairTexture(0x41000000u, 0x41000000u, 0x42000000u, 0x43000000u, 0x44000000u));
  assert(IsKnownHairTexture(0x43000000u, 0x41000000u, 0x42000000u, 0x43000000u, 0x44000000u));
  assert(!IsKnownHairTexture(0x49000000u, 0x41000000u, 0x42000000u, 0x43000000u, 0x44000000u));
  assert(!IsKnownHairTexture(0u, 0u, 0x42000000u, 0u, 0u));
}
