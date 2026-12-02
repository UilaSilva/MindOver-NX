#include "game_object_lookup.h"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <unordered_map>

using more_players::game_object_lookup::FindPlayer;
using more_players::game_object_lookup::NameAddress;
using more_players::game_object_lookup::PlayerBody;
using more_players::game_object_lookup::PlayerSlots;
using more_players::game_object_lookup::GetPlayerSlots;
using more_players::game_object_lookup::kGameObjectSingleton;

int main() {
  constexpr uint32_t extra_block = 0x40001000;
  std::unordered_map<uint32_t, uint32_t> words;
  unsigned reads = 0;
  const auto read32 = [&](uint32_t address) {
    ++reads;
    const auto found = words.find(address);
    return found == words.end() ? 0u : found->second;
  };

  PlayerSlots slots;
  assert(GetPlayerSlots(kGameObjectSingleton, 0, extra_block, slots));
  assert(slots.character == kGameObjectSingleton + 16);
  assert(slots.titan == kGameObjectSingleton + 24);
  assert(GetPlayerSlots(kGameObjectSingleton, 1, extra_block, slots));
  assert(slots.character == kGameObjectSingleton + 20);
  assert(slots.titan == kGameObjectSingleton + 28);
  assert(!GetPlayerSlots(0x10, 0, extra_block, slots));
  assert(!GetPlayerSlots(kGameObjectSingleton, 4, extra_block, slots));
  assert(!GetPlayerSlots(kGameObjectSingleton, 2, 0, slots));

  // This reproduces the V21 crash input: it must return the existing
  // “no player” value without asking the memory reader to touch guest 0x20.
  reads = 0;
  assert(FindPlayer(0x10, 0x1234, 2, extra_block, false, read32) == -1);
  assert(reads == 0);

  words[kGameObjectSingleton + 16] = 0x1111;
  words[kGameObjectSingleton + 20] = 0x2222;
  words[kGameObjectSingleton + 24] = 0xAAAA;
  words[kGameObjectSingleton + 28] = 0xBBBB;
  assert(FindPlayer(kGameObjectSingleton, 0x1111, 2, extra_block, false, read32) == 0);
  assert(FindPlayer(kGameObjectSingleton, 0x2222, 2, extra_block, false, read32) == 1);
  assert(FindPlayer(kGameObjectSingleton, 0x9999, 2, extra_block, false, read32) == -1);
  assert(FindPlayer(0x10, 0x1111, 2, extra_block, false, read32) == -1);
  assert(FindPlayer(kGameObjectSingleton, 0xBBBB, 2, extra_block, true, read32) == 1);

  words[extra_block + 32] = 0x3333;
  words[extra_block + 36] = 0x4444;
  words[extra_block + 40] = 0xCCCC;
  words[extra_block + 44] = 0xDDDD;
  assert(FindPlayer(0x10, 0x3333, 4, extra_block, false, read32) == 2);
  assert(FindPlayer(0x10, 0x4444, 4, extra_block, false, read32) == 3);
  assert(FindPlayer(0x10, 0xDDDD, 4, extra_block, true, read32) == 3);

  assert(PlayerBody(kGameObjectSingleton, 0, extra_block, read32) == 0xAAAA);
  words[kGameObjectSingleton + 24] = 0xABCD;
  assert(PlayerBody(kGameObjectSingleton, 0, extra_block, read32) == 0xABCD);
  assert(PlayerBody(0x10, 0, extra_block, read32) == 0);
  assert(PlayerBody(kGameObjectSingleton, 2, 0, read32) == 0);

  assert(NameAddress(0x10, 0, extra_block, 64, 48) == 0);
  assert(NameAddress(kGameObjectSingleton, 1, extra_block, 64, 48) ==
         kGameObjectSingleton + 172);
  assert(NameAddress(0x10, 2, extra_block, 64, 48) == extra_block + 48);
  assert(NameAddress(kGameObjectSingleton, 2, 0, 64, 48) == 0);

  std::cout << "PASS: invalid singleton rejected without guest read\n"
               "PASS: character/titan lookups preserve player results\n"
               "PASS: player body and carried-name slots validate lifecycle\n";
}
