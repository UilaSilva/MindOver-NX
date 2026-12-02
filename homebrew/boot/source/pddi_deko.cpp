#include "pddi_deko.h"

#include <atomic>
#include <deko3d.h>
#include <rex/logging.h>

namespace mindover::boot {
namespace {

struct DekoState {
  DkDevice device = nullptr;
  DkQueue queue = nullptr;
  DkMemBlock cmd_mem = nullptr;
  DkCmdBuf cmd_buf = nullptr;
  std::atomic<bool> ready{false};
  std::atomic<uint64_t> fences_submitted{0};
};

DekoState g_dk;

}  // namespace

bool PddiDekoInit() {
  if (g_dk.ready.load(std::memory_order_acquire)) {
    return true;
  }

  DkDeviceMaker dev_maker;
  dkDeviceMakerDefaults(&dev_maker);
  g_dk.device = dkDeviceCreate(&dev_maker);
  if (!g_dk.device) {
    REXLOG_ERROR("PDDI-deko3d: dkDeviceCreate falhou");
    return false;
  }

  DkQueueMaker q_maker;
  dkQueueMakerDefaults(&q_maker, g_dk.device);
  q_maker.flags = DkQueueFlags_Graphics;
  g_dk.queue = dkQueueCreate(&q_maker);
  if (!g_dk.queue) {
    REXLOG_ERROR("PDDI-deko3d: dkQueueCreate falhou");
    PddiDekoShutdown();
    return false;
  }

  DkMemBlockMaker mem_maker;
  dkMemBlockMakerDefaults(&mem_maker, g_dk.device, 16 * DK_MEMBLOCK_ALIGNMENT);
  mem_maker.flags = DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached;
  g_dk.cmd_mem = dkMemBlockCreate(&mem_maker);
  if (!g_dk.cmd_mem) {
    REXLOG_ERROR("PDDI-deko3d: dkMemBlockCreate falhou");
    PddiDekoShutdown();
    return false;
  }

  DkCmdBufMaker cb_maker;
  dkCmdBufMakerDefaults(&cb_maker, g_dk.device);
  g_dk.cmd_buf = dkCmdBufCreate(&cb_maker);
  if (!g_dk.cmd_buf) {
    REXLOG_ERROR("PDDI-deko3d: dkCmdBufCreate falhou");
    PddiDekoShutdown();
    return false;
  }
  dkCmdBufAddMemory(g_dk.cmd_buf, g_dk.cmd_mem, 0, 16 * DK_MEMBLOCK_ALIGNMENT);

  g_dk.ready.store(true, std::memory_order_release);
  REXLOG_INFO("PDDI-deko3d: dispositivo, fila grafica e CmdBuf inicializados (modo headless)");
  return true;
}

void PddiDekoOnSwap(uint64_t /*swap_index*/) {
  if (!g_dk.ready.load(std::memory_order_acquire) || !g_dk.queue) {
    return;
  }
  DkFence fence{};
  dkQueueSignalFence(g_dk.queue, &fence, false);
  dkQueueFlush(g_dk.queue);
  dkFenceWait(&fence, -1);
  g_dk.fences_submitted.fetch_add(1, std::memory_order_relaxed);
}

void PddiDekoShutdown() {
  g_dk.ready.store(false, std::memory_order_release);
  if (g_dk.queue) {
    dkQueueWaitIdle(g_dk.queue);
    dkQueueDestroy(g_dk.queue);
    g_dk.queue = nullptr;
  }
  if (g_dk.cmd_buf) {
    dkCmdBufDestroy(g_dk.cmd_buf);
    g_dk.cmd_buf = nullptr;
  }
  if (g_dk.cmd_mem) {
    dkMemBlockDestroy(g_dk.cmd_mem);
    g_dk.cmd_mem = nullptr;
  }
  if (g_dk.device) {
    dkDeviceDestroy(g_dk.device);
    g_dk.device = nullptr;
  }
}

bool PddiDekoReady() { return g_dk.ready.load(std::memory_order_acquire); }

uint64_t PddiDekoSubmittedFences() {
  return g_dk.fences_submitted.load(std::memory_order_relaxed);
}

}  // namespace mindover::boot
