#pragma once
#include <cstdint>

namespace mindover::boot {

bool StartVblank();
bool SetVblankCallback(uint32_t callback, uint32_t argument);
bool StopVblank();

bool InitCommandRing(uint32_t ring_physical, uint32_t size_log2);
bool SetCommandRingWriteBack(uint32_t writeback_physical);
bool KickCommandRing(uint32_t write_index);
bool StopCommandRing();

struct VblankStats {
  uint64_t entered;
  uint64_t returned;
  uint64_t late;
};
VblankStats ReadVblankStats();

struct RingStats {
  uint64_t packets;
  uint64_t fences;
  uint64_t interrupts;
  uint64_t swaps;
  uint64_t unknown;
};
RingStats ReadRingStats();

}  // namespace mindover::boot
