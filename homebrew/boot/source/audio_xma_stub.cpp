// Stub minimo de XmaDecoder/XmaContext para o boot headless sem FFmpeg.
// Permite linkar rexaudio + xboxkrnl_audio_xma sem compilar libavcodec/libavutil nesta fase.

#include <rex/audio/xma/context.h>
#include <rex/audio/xma/decoder.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>

namespace rex::audio {

XmaContext::XmaContext() = default;
XmaContext::~XmaContext() = default;

int XmaContext::Setup(uint32_t id, memory::Memory* memory, uint32_t guest_ptr) {
  id_ = id;
  memory_ = memory;
  guest_ptr_ = guest_ptr;
  return 0;
}

bool XmaContext::Work() {
  return false;
}

void XmaContext::Enable() {
  is_enabled_.store(true, std::memory_order_relaxed);
}

bool XmaContext::Block(bool /*poll*/) {
  return true;
}

void XmaContext::Clear() {}
void XmaContext::Disable() {
  is_enabled_.store(false, std::memory_order_relaxed);
}
void XmaContext::Release() {}

XmaDecoder::XmaDecoder(runtime::FunctionDispatcher* function_dispatcher)
    : function_dispatcher_(function_dispatcher),
      context_bitmap_(kContextCount) {}

XmaDecoder::~XmaDecoder() {
  Shutdown();
}

X_STATUS XmaDecoder::Setup(system::KernelState* kernel_state) {
  memory_ = kernel_state->memory();
  REXLOG_INFO("XmaDecoder stub inicializado (boot sem FFmpeg)");
  return X_STATUS_SUCCESS;
}

void XmaDecoder::Shutdown() {
  worker_running_.store(false, std::memory_order_relaxed);
}

uint32_t XmaDecoder::AllocateContext() {
  size_t index = context_bitmap_.Acquire();
  if (index >= kContextCount) {
    return 0;
  }
  return context_data_first_ptr_ + static_cast<uint32_t>(index) * sizeof(XMA_CONTEXT_DATA);
}

void XmaDecoder::ReleaseContext(uint32_t guest_ptr) {
  int id = GetContextId(guest_ptr);
  if (id >= 0) {
    context_bitmap_.Release(static_cast<size_t>(id));
  }
}

bool XmaDecoder::BlockOnContext(uint32_t /*guest_ptr*/, bool /*poll*/) {
  return true;
}

int XmaDecoder::GetContextId(uint32_t guest_ptr) {
  if (guest_ptr < context_data_first_ptr_ || guest_ptr >= context_data_last_ptr_) {
    return -1;
  }
  return static_cast<int>((guest_ptr - context_data_first_ptr_) / sizeof(XMA_CONTEXT_DATA));
}

uint32_t XmaDecoder::ReadRegister(uint32_t /*addr*/) {
  return 0;
}

void XmaDecoder::WriteRegister(uint32_t /*addr*/, uint32_t /*value*/) {}
void XmaDecoder::Pause() { paused_.store(true, std::memory_order_relaxed); }
void XmaDecoder::Resume() { paused_.store(false, std::memory_order_relaxed); }
void XmaDecoder::WorkerThreadMain() {}

}  // namespace rex::audio
