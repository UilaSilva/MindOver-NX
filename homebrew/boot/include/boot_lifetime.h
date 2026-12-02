#pragma once
#include <cstdint>

namespace boot {
class GuestCreation {
 public:
  explicit GuestCreation(bool guest);
  ~GuestCreation();
  bool admitted() const { return admitted_; }
 private:
  bool guest_, previous_, admitted_;
};
bool Closing();
void CloseAdmission();
bool DrainGuests();
void RequireNoWorkers();
[[noreturn]] void FatalExit(const char* reason);
void CountXmaAllocated();
void CountXmaPacket();
void CountXmaDecoded();
void ReadXma(uint64_t& allocated, uint64_t& packets, uint64_t& decoded);
}
