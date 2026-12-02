// Interposição local de pthread_create para ciclo de vida do jogo, contadores XMA,
// registro libnx de threads e posix_memalign. O profiler está em switch_perf.cpp do cott-nx.
#include "boot_lifetime.h"
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <malloc.h>
#include <pthread.h>
#include <switch.h>

extern "C" {
void RexSwitchRegisterCurrentThread(void);
void RexSwitchUnregisterCurrentThread(void);

}

namespace {


// Reserva a contagem antes de pthread_create, inclusive para threads suspensas.
thread_local bool creating_guest = false;
Mutex life_mutex;
CondVar life_changed;
bool closing = false;
unsigned guests = 0, workers = 0;
std::atomic<uint64_t> allocated{0}, packets{0}, decoded{0};

struct PthreadWrapArg {
  void* (*start_routine)(void*);
  void* arg;
  bool guest;
};

void CleanupUnregisterThread(void* raw) {
  RexSwitchUnregisterCurrentThread();
  auto* wrap = static_cast<PthreadWrapArg*>(raw);
  mutexLock(&life_mutex);
  if (wrap->guest) --guests;
  --workers;
  condvarWakeAll(&life_changed);
  mutexUnlock(&life_mutex);
  std::free(wrap);
}

void* PthreadWrapEntry(void* raw) {
  auto* wrap = static_cast<PthreadWrapArg*>(raw);
  void* (*fn)(void*) = wrap->start_routine;
  void* arg = wrap->arg;
  RexSwitchRegisterCurrentThread();
  void* ret = nullptr;
  pthread_cleanup_push(CleanupUnregisterThread, wrap);
  ret = fn(arg);
  pthread_cleanup_pop(1);
  return ret;
}

}  // namespace

extern "C" {

int posix_memalign(void** memptr, size_t alignment, size_t size) {
  if (!memptr || alignment < sizeof(void*) || (alignment & (alignment - 1)) != 0) {
    return EINVAL;
  }
  void* ptr = memalign(alignment, size ? size : 1);
  if (!ptr) {
    return ENOMEM;
  }
  *memptr = ptr;
  return 0;
}

int __real_pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                          void* (*start_routine)(void*), void* arg);

int __wrap_pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                          void* (*start_routine)(void*), void* arg) {
  auto* wrap = static_cast<PthreadWrapArg*>(std::malloc(sizeof(PthreadWrapArg)));
  if (!wrap) {
    return ENOMEM;
  }
  mutexLock(&life_mutex);
  if (closing) {
    mutexUnlock(&life_mutex);
    std::free(wrap);
    return EAGAIN;
  }
  ++workers;
  wrap->guest = creating_guest;
  if (wrap->guest) ++guests;
  mutexUnlock(&life_mutex);
  wrap->start_routine = start_routine;
  wrap->arg = arg;
  const int rc = __real_pthread_create(thread, attr, PthreadWrapEntry, wrap);
  if (rc != 0) {
    mutexLock(&life_mutex);
    if (wrap->guest) --guests;
    --workers;
    condvarWakeAll(&life_changed);
    mutexUnlock(&life_mutex);
    std::free(wrap);
  }
  return rc;
}

}  // extern "C"

namespace rex::ui {
bool DebugOverlayAbierto() { return false; }
}

namespace boot {
GuestCreation::GuestCreation(bool guest) : guest_(guest), previous_(creating_guest) {
  mutexLock(&life_mutex);
  admitted_ = !closing;
  if (admitted_ && guest_) ++guests;
  creating_guest = guest;
  mutexUnlock(&life_mutex);
}
GuestCreation::~GuestCreation() {
  creating_guest = previous_;
  mutexLock(&life_mutex);
  if (admitted_ && guest_) --guests;
  condvarWakeAll(&life_changed);
  mutexUnlock(&life_mutex);
}
void CloseAdmission() {
  mutexLock(&life_mutex);
  closing = true;
  mutexUnlock(&life_mutex);
}
bool Closing() {
  mutexLock(&life_mutex);
  bool result = closing;
  mutexUnlock(&life_mutex);
  return result;
}
static bool Drain(unsigned& count) {
  const auto deadline = armGetSystemTick() + armGetSystemTickFreq() * 2;
  mutexLock(&life_mutex);
  while (count) {
    auto now = armGetSystemTick();
    if (now >= deadline) break;
    condvarWaitTimeout(&life_changed, &life_mutex, armTicksToNs(deadline - now));
  }
  bool done = count == 0;
  mutexUnlock(&life_mutex);
  return done;
}
bool DrainGuests() { return Drain(guests); }
void RequireNoWorkers() {
  if (!Drain(workers)) FatalExit("pthread ainda ativa antes da destruicao do kernel");
}
void CountXmaAllocated() { ++allocated; }
void CountXmaPacket() { ++packets; }
void CountXmaDecoded() { ++decoded; }
void ReadXma(uint64_t& a, uint64_t& p, uint64_t& d) { a=allocated.load(); p=packets.load(); d=decoded.load(); }
}

