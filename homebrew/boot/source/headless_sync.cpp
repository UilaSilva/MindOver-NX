// Sincronizacao grafica headless: VBlank (60 Hz) + Command Ring PM4 real.
// Temporizacao e ABI conforme MindOver-Recomp/src/system/{vblank.cpp, command_ring.cpp} (GPL-3.0).
#include "headless_sync.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>
#include <rex/system/xthread.h>
#include <rex/thread/mutex.h>

namespace mindover::boot {
namespace {

using Clock = std::chrono::steady_clock;

constexpr uint64_t kSourceVblank = 0;
constexpr uint64_t kSourceCommandStream = 1;

constexpr uint32_t kRegScratch0 = 0x0578;
constexpr uint32_t kRegScratch7 = 0x057F;
constexpr uint32_t kRegScratchUmsk = 0x01DC;
constexpr uint32_t kRegScratchAddr = 0x01DD;
constexpr uint32_t kRegCoherStatusHost = 0x0A31;
constexpr uint32_t kRegVgtEventInitiator = 0x21F9;
constexpr uint32_t kRegisterCount = 0x8000;

// Opcodes Type-3 do Xenos (sincronizacao + desenho/estado conhecidos).
enum : uint32_t {
  kOpNop = 0x10,
  kOpIndirectBufferPfd = 0x37,
  kOpWaitRegMem = 0x3C,
  kOpMemWrite = 0x3D,
  kOpRegToMem = 0x3E,
  kOpIndirectBuffer = 0x3F,
  kOpRegRmw = 0x21,
  kOpCondWrite = 0x45,
  kOpEventWrite = 0x46,
  kOpInterrupt = 0x54,
  kOpEventWriteShd = 0x58,
  kOpSetBinMask = 0x50,
  kOpSetBinSelect = 0x51,
  kOpSetBinMaskLo = 0x60,
  kOpSetBinMaskHi = 0x61,
  kOpSetBinSelectLo = 0x62,
  kOpSetBinSelectHi = 0x63,
  kOpXeSwap = 0x64,
  // Opcodes de desenho/estado conhecidos (ignorados em modo headless, sem inventar dados):
  kOpDrawIndx = 0x22,
  kOpDrawIndx2 = 0x36,
  kOpSetConstant = 0x2D,
  kOpLoadAluConstant = 0x2F,
  kOpImLoad = 0x27,
  kOpImLoadImmediate = 0x2B,
  kOpSetShaderConstants = 0x49,
  kOpContextUpdate = 0x5E,
  kOpInvalidateState = 0x3B,
  kOpSurfaceSync = 0x43,
  kOpMeInit = 0x48,
};

std::atomic<bool> stopping{false};
uint32_t callback_address = 0;
uint32_t callback_argument = 0;  // protegido pelo lock global recursivo do dispatcher
std::atomic<uint64_t> entered{0}, returned{0}, late{0};
rex::system::object_ref<rex::system::XHostThread> worker;

struct RingState {
  std::atomic<bool> active{false};
  std::atomic<bool> stop{false};
  uint32_t ring_physical = 0;
  uint32_t ring_words = 0;
  uint32_t writeback_physical = 0;

  std::mutex mutex;
  std::condition_variable wake;
  std::atomic<uint32_t> write_index{0};
  uint32_t read_index = 0;

  std::vector<uint32_t> regs = std::vector<uint32_t>(kRegisterCount, 0);
  uint64_t bin_select = 0xFFFFFFFFull;
  uint64_t bin_mask = 0xFFFFFFFFull;
  std::atomic<uint32_t> counter{0};

  rex::system::object_ref<rex::system::XHostThread> thread;
  rex::system::XThread* self = nullptr;

  std::atomic<uint64_t> packets{0};
  std::atomic<uint64_t> fences{0};
  std::atomic<uint64_t> interrupts{0};
  std::atomic<uint64_t> swaps{0};
  std::atomic<uint64_t> unknown{0};
};
RingState g_ring;

uint8_t* Physical(uint32_t address) {
  auto* ks = REX_KERNEL_STATE();
  auto* mem = ks ? ks->memory() : nullptr;
  return mem ? mem->TranslatePhysical(address) : nullptr;
}

uint32_t ReadBe(const uint8_t* p) {
  return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

uint32_t GpuSwap(uint32_t value, uint32_t endian) {
  switch (endian & 3) {
    case 1:
      return ((value << 8) & 0xFF00FF00) | ((value >> 8) & 0x00FF00FF);
    case 2:
      return __builtin_bswap32(value);
    case 3:
      return (value >> 16) | (value << 16);
    default:
      return value;
  }
}

void StoreHost(uint32_t physical, uint32_t value) {
  if (uint8_t* p = Physical(physical)) {
    std::memcpy(p, &value, 4);
  }
}

uint32_t LoadHost(uint32_t physical) {
  uint32_t v = 0;
  if (const uint8_t* p = Physical(physical)) {
    std::memcpy(&v, p, 4);
  }
  return v;
}

void WriteMemory(uint32_t address_and_endian, uint32_t value) {
  StoreHost(address_and_endian & ~3u, GpuSwap(value, address_and_endian & 3));
}

uint32_t ReadMemory(uint32_t address_and_endian) {
  return GpuSwap(LoadHost(address_and_endian & ~3u), address_and_endian & 3);
}

struct Reader {
  uint32_t base;
  uint32_t capacity;
  uint32_t offset;
  uint32_t end;
  uint32_t Left() const { return end >= offset ? end - offset : capacity - offset + end; }
  uint32_t Read() {
    const uint8_t* p = Physical(base + 4 * offset);
    const uint32_t value = p ? ReadBe(p) : 0;
    offset = (offset + 1) % capacity;
    return value;
  }
};

uint32_t ReadRegister(uint32_t index) { return index < kRegisterCount ? g_ring.regs[index] : 0; }

void WriteRegister(uint32_t index, uint32_t value) {
  if (index >= kRegisterCount) {
    return;
  }
  g_ring.regs[index] = value;
  if (index >= kRegScratch0 && index <= kRegScratch7) {
    const uint32_t n = index - kRegScratch0;
    if ((1u << n) & g_ring.regs[kRegScratchUmsk]) {
      const uint32_t at = g_ring.regs[kRegScratchAddr] + 4 * n;
      StoreHost(at, __builtin_bswap32(value));
      g_ring.fences.fetch_add(1, std::memory_order_relaxed);
    }
  } else if (index == kRegCoherStatusHost) {
    g_ring.regs[index] = value | 0x80000000u;
  }
}

bool Test(uint32_t function, uint32_t value, uint32_t mask, uint32_t ref) {
  value &= mask;
  switch (function & 7) {
    case 1:
      return value < ref;
    case 2:
      return value <= ref;
    case 3:
      return value == ref;
    case 4:
      return value != ref;
    case 5:
      return value >= ref;
    case 6:
      return value > ref;
    case 7:
      return true;
    default:
      return false;
  }
}

void RunBuffer(Reader& r, int depth);

void Type3(Reader& r, uint32_t header, int depth) {
  const uint32_t opcode = (header >> 8) & 0x7F;
  const uint32_t count = ((header >> 16) & 0x3FFF) + 1;
  const uint32_t data_end = (r.offset + count) % r.capacity;
  if ((header & 1) && ((g_ring.bin_select & g_ring.bin_mask) == 0 || opcode == kOpXeSwap)) {
    r.offset = data_end;
    return;
  }
  switch (opcode) {
    case kOpNop:
    case kOpDrawIndx:
    case kOpDrawIndx2:
    case kOpSetConstant:
    case kOpLoadAluConstant:
    case kOpImLoad:
    case kOpImLoadImmediate:
    case kOpSetShaderConstants:
    case kOpContextUpdate:
    case kOpInvalidateState:
    case kOpSurfaceSync:
    case kOpMeInit:
      break;
    case kOpIndirectBuffer:
    case kOpIndirectBufferPfd: {
      const uint32_t address = r.Read() & 0x1FFFFFFF;
      const uint32_t words = r.Read() & 0xFFFFF;
      if (depth < 4 && words) {
        Reader sub{address, words + 1, 0, words};
        RunBuffer(sub, depth + 1);
      }
    } break;
    case kOpWaitRegMem: {
      const uint32_t info = r.Read(), poll = r.Read(), ref = r.Read(), mask = r.Read(),
                     wait = r.Read();
      for (;;) {
        uint32_t value;
        if (info & 0x10) {
          value = ReadMemory(poll);
        } else {
          if (poll == kRegCoherStatusHost) {
            g_ring.regs[poll] = 0;
          }
          value = ReadRegister(poll);
        }
        if (Test(info, value, mask, ref)) {
          break;
        }
        if (g_ring.stop.load(std::memory_order_acquire) ||
            !g_ring.active.load(std::memory_order_acquire)) {
          break;
        }
        if (wait >= 0x100) {
          std::this_thread::sleep_for(std::chrono::milliseconds(wait / 0x100));
        } else {
          std::this_thread::yield();
        }
      }
    } break;
    case kOpRegRmw: {
      const uint32_t info = r.Read(), and_mask = r.Read(), or_mask = r.Read();
      uint32_t value = ReadRegister(info & 0x1FFF);
      value &= (info >> 31) ? ReadRegister(and_mask & 0x1FFF) : and_mask;
      value |= ((info >> 30) & 1) ? ReadRegister(or_mask & 0x1FFF) : or_mask;
      WriteRegister(info & 0x1FFF, value);
    } break;
    case kOpRegToMem: {
      const uint32_t reg = r.Read(), address = r.Read();
      WriteMemory(address, ReadRegister(reg));
    } break;
    case kOpMemWrite: {
      uint32_t address = r.Read();
      for (uint32_t i = 0; i + 1 < count; ++i, address += 4) {
        WriteMemory(address, r.Read());
      }
    } break;
    case kOpCondWrite: {
      const uint32_t info = r.Read(), poll = r.Read(), ref = r.Read(), mask = r.Read(),
                     target = r.Read(), data = r.Read();
      const uint32_t value = (info & 0x10) ? ReadMemory(poll) : ReadRegister(poll);
      if (Test(info, value, mask, ref)) {
        if (info & 0x100) {
          WriteMemory(target, data);
        } else {
          WriteRegister(target, data);
        }
      }
    } break;
    case kOpEventWrite:
      WriteRegister(kRegVgtEventInitiator, r.Read() & 0x3F);
      break;
    case kOpEventWriteShd: {
      const uint32_t initiator = r.Read(), address = r.Read(), value = r.Read();
      WriteRegister(kRegVgtEventInitiator, initiator & 0x3F);
      WriteMemory(address, (initiator >> 31) ? g_ring.counter.load() : value);
      g_ring.fences.fetch_add(1, std::memory_order_relaxed);
    } break;
    case kOpInterrupt: {
      const uint32_t cpu_mask = r.Read();
      auto lock = rex::thread::global_critical_region::AcquireDirect();
      if (!stopping.load() && callback_address && g_ring.self) {
        auto* dispatcher = REX_KERNEL_STATE()->function_dispatcher();
        for (uint8_t cpu = 0; cpu < 6; ++cpu) {
          if (!(cpu_mask & (1u << cpu))) {
            continue;
          }
          g_ring.self->SetActiveCpu(cpu);
          uint64_t args[] = {kSourceCommandStream, callback_argument};
          dispatcher->ExecuteInterrupt(g_ring.self->thread_state(), callback_address, args, 2);
          g_ring.interrupts.fetch_add(1, std::memory_order_relaxed);
        }
      }
    } break;
    case kOpXeSwap:
      g_ring.counter.fetch_add(1, std::memory_order_relaxed);
      g_ring.swaps.fetch_add(1, std::memory_order_relaxed);
      break;
    case kOpSetBinMaskLo:
      g_ring.bin_mask = (g_ring.bin_mask & ~0xFFFFFFFFull) | r.Read();
      break;
    case kOpSetBinMaskHi:
      g_ring.bin_mask = (g_ring.bin_mask & 0xFFFFFFFFull) | (uint64_t(r.Read()) << 32);
      break;
    case kOpSetBinSelectLo:
      g_ring.bin_select = (g_ring.bin_select & ~0xFFFFFFFFull) | r.Read();
      break;
    case kOpSetBinSelectHi:
      g_ring.bin_select = (g_ring.bin_select & 0xFFFFFFFFull) | (uint64_t(r.Read()) << 32);
      break;
    case kOpSetBinMask: {
      const uint64_t hi = r.Read(), lo = r.Read();
      g_ring.bin_mask = (hi << 32) | lo;
    } break;
    case kOpSetBinSelect: {
      const uint64_t hi = r.Read(), lo = r.Read();
      g_ring.bin_select = (hi << 32) | lo;
    } break;
    default: {
      g_ring.unknown.fetch_add(1, std::memory_order_relaxed);
      static uint64_t logged_opcodes_lo = 0;
      static uint64_t logged_opcodes_hi = 0;
      uint64_t* mask_ptr = (opcode < 64) ? &logged_opcodes_lo : &logged_opcodes_hi;
      const uint64_t bit = 1ull << (opcode & 63);
      if ((*mask_ptr & bit) == 0) {
        *mask_ptr |= bit;
        REXLOG_WARN("CommandRing: opcode Type-3 desconhecido 0x{:02X} (count={})", opcode, count);
      }
    } break;
  }
  r.offset = data_end;
}

void RunBuffer(Reader& r, int depth) {
  while (r.Left() > 0 && !g_ring.stop.load(std::memory_order_acquire)) {
    const uint32_t header = r.Read();
    g_ring.packets.fetch_add(1, std::memory_order_relaxed);
    if (header == 0) {
      continue;
    }
    switch (header >> 30) {
      case 0: {
        const uint32_t count = ((header >> 16) & 0x3FFF) + 1;
        const uint32_t base = header & 0x7FFF;
        const bool one = (header >> 15) & 1;
        for (uint32_t m = 0; m < count; ++m) {
          WriteRegister(one ? base : base + m, r.Read());
        }
      } break;
      case 1: {
        const uint32_t a = r.Read(), b = r.Read();
        WriteRegister(header & 0x7FF, a);
        WriteRegister((header >> 11) & 0x7FF, b);
      } break;
      case 2:
        break;
      default:
        Type3(r, header, depth);
        break;
    }
  }
}

int VblankMain() {
  auto* self = rex::system::XThread::GetCurrentThread();
  auto* dispatcher = REX_KERNEL_STATE()->function_dispatcher();
  self->SetActiveCpu(2);
  const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / 60));
  auto next = Clock::now() + period;
  while (!stopping.load()) {
    std::this_thread::sleep_until(next);
    auto lock = rex::thread::global_critical_region::AcquireDirect();
    if (stopping.load()) {
      break;
    }
    const auto now = Clock::now();
    if (now - next >= period) {
      ++late;
      next = now;
    }
    if (callback_address) {
      uint64_t args[] = {kSourceVblank, callback_argument};
      ++entered;
      dispatcher->ExecuteInterrupt(self->thread_state(), callback_address, args, 2);
      ++returned;
      g_ring.counter.fetch_add(1, std::memory_order_relaxed);
    }
    next += period;
  }
  return 0;
}

int RingMain() {
  g_ring.self = rex::system::XThread::GetCurrentThread();
  while (!g_ring.stop.load(std::memory_order_acquire)) {
    uint32_t write_index = 0;
    {
      std::unique_lock<std::mutex> lock(g_ring.mutex);
      g_ring.wake.wait_for(lock, std::chrono::milliseconds(50), [] {
        return g_ring.stop.load(std::memory_order_acquire) ||
               g_ring.write_index.load(std::memory_order_acquire) != g_ring.read_index;
      });
      if (g_ring.stop.load(std::memory_order_acquire)) {
        break;
      }
      write_index = g_ring.write_index.load(std::memory_order_acquire);
    }
    if (write_index != g_ring.read_index && g_ring.ring_words > 0) {
      Reader r{g_ring.ring_physical, g_ring.ring_words, g_ring.read_index,
               write_index % g_ring.ring_words};
      RunBuffer(r, 0);
      g_ring.read_index = write_index % g_ring.ring_words;
      if (g_ring.writeback_physical) {
        StoreHost(g_ring.writeback_physical, __builtin_bswap32(g_ring.read_index));
      }
    }
  }
  return 0;
}

}  // namespace

bool StartVblank() {
  worker = rex::system::object_ref<rex::system::XHostThread>(
      new rex::system::XHostThread(REX_KERNEL_STATE(), 128 * 1024, 0, VblankMain));
  worker->set_name("VBlank");
  return XSUCCEEDED(worker->Create());
}

bool SetVblankCallback(uint32_t callback, uint32_t argument) {
  auto lock = rex::thread::global_critical_region::AcquireDirect();
  if (stopping.load()) {
    return false;
  }
  if (callback && !REX_KERNEL_STATE()->function_dispatcher()->GetFunction(callback)) {
    REXLOG_ERROR("VBlank: callback sem funcao registrada: {:08X}", callback);
    callback_address = 0;
    return false;
  }
  REXLOG_INFO("VBlank: registro callback={:08X} argumento={:08X}", callback, argument);
  callback_argument = argument;
  callback_address = callback;
  return true;
}

bool StopVblank() {
  stopping.store(true);
  if (!worker) {
    return true;
  }
  if (!worker->thread() ||
      rex::thread::Wait(worker->thread(), false, std::chrono::milliseconds(1000)) !=
          rex::thread::WaitResult::kSuccess) {
    return false;
  }
  worker.reset();
  return true;
}

bool InitCommandRing(uint32_t ring_physical, uint32_t size_log2) {
  if (g_ring.stop.load(std::memory_order_acquire)) {
    return false;
  }
  g_ring.ring_physical = ring_physical;
  g_ring.ring_words = (uint32_t(1) << (size_log2 + 3)) / 4;
  g_ring.read_index = 0;
  g_ring.write_index.store(0, std::memory_order_release);
  if (!g_ring.thread) {
    g_ring.thread = rex::system::object_ref<rex::system::XHostThread>(
        new rex::system::XHostThread(REX_KERNEL_STATE(), 128 * 1024, 0, RingMain));
    g_ring.thread->set_name("Command Ring");
    if (XFAILED(g_ring.thread->Create())) {
      g_ring.thread.reset();
      return false;
    }
  }
  g_ring.active.store(true, std::memory_order_release);
  REXLOG_INFO("CommandRing: inicializado ({} KB em {:08X})", g_ring.ring_words * 4 / 1024,
              g_ring.ring_physical);
  return true;
}

bool SetCommandRingWriteBack(uint32_t writeback_physical) {
  if (!g_ring.active.load(std::memory_order_acquire)) {
    return false;
  }
  g_ring.writeback_physical = writeback_physical;
  REXLOG_INFO("CommandRing: writeback em {:08X}", writeback_physical);
  return true;
}

bool KickCommandRing(uint32_t write_index) {
  if (!g_ring.active.load(std::memory_order_acquire) ||
      g_ring.stop.load(std::memory_order_acquire)) {
    return false;
  }
  {
    std::lock_guard<std::mutex> lock(g_ring.mutex);
    g_ring.write_index.store(write_index, std::memory_order_release);
  }
  g_ring.wake.notify_one();
  return true;
}

bool StopCommandRing() {
  g_ring.active.store(false, std::memory_order_release);
  g_ring.stop.store(true, std::memory_order_release);
  g_ring.wake.notify_all();
  if (!g_ring.thread) {
    return true;
  }
  if (!g_ring.thread->thread() ||
      rex::thread::Wait(g_ring.thread->thread(), false, std::chrono::milliseconds(1000)) !=
          rex::thread::WaitResult::kSuccess) {
    return false;
  }
  g_ring.thread.reset();
  return true;
}

VblankStats ReadVblankStats() { return {entered.load(), returned.load(), late.load()}; }

RingStats ReadRingStats() {
  return {g_ring.packets.load(), g_ring.fences.load(), g_ring.interrupts.load(),
          g_ring.swaps.load(), g_ring.unknown.load()};
}

}  // namespace mindover::boot
