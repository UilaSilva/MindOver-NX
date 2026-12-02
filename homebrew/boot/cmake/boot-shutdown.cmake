# Overlays privados da Boot. O checkout do SDK permanece reproduzível e intacto.
function(boot_overlay unit)
    set(origin "${COTT_SDK}/src/${unit}.cpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${origin}")
    file(READ "${origin}" source)
    foreach(i RANGE 1 ${ARGC} 2)
        if(i GREATER_EQUAL ARGC)
            break()
        endif()
        math(EXPR j "${i}+1")
        set(before "${ARGV${i}}")
        set(after "${ARGV${j}}")
        string(FIND "${source}" "${before}" index)
        if(index LESS 0)
            message(FATAL_ERROR "Base incompatível em ${unit}: ${before}")
        endif()
        string(REPLACE "${before}" "${after}" source "${source}")
    endforeach()
    string(PREPEND source "#include \"${CMAKE_CURRENT_SOURCE_DIR}/include/boot_lifetime.h\"\n")
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/boot-overlay/${unit}.cpp" CONTENT "${source}" @ONLY)
endfunction()

boot_overlay(system/xthread
    [[#include "../core/threading_switch.h"]] "#include \"${COTT_SDK}/src/core/threading_switch.h\""
    [[X_STATUS XThread::Create() {]] [[X_STATUS XThread::Create() {
  boot::GuestCreation creation(is_guest_thread());
  if (!creation.admitted()) return X_STATUS_UNSUCCESSFUL;]])
boot_overlay(core/timer_queue
    [[  ~TimerQueue() {]] [[  void StopAndJoin() {
    dispatch_thread_.request_stop();
    if (dispatch_thread_.joinable()) dispatch_thread_.join();
  }
  ~TimerQueue() {]]
    [[rex::thread::TimerQueue timer_queue_;]] [[rex::thread::TimerQueue timer_queue_;
extern "C" void BootStopTimerQueue() { timer_queue_.StopAndJoin(); }]])
boot_overlay(audio/audio_system
    [[  if (xma_decoder_) {
    xma_decoder_->Shutdown();
  }

  worker_running_ = false;]] [[  worker_running_ = false;]]
    [[  // Destroy all active client drivers]] [[  if (xma_decoder_) xma_decoder_->Shutdown();
  // Destroy all active client drivers]]
    [[worker_thread_->Terminate(0);]] [[boot::FatalExit("AudioWorker nao encerrou");]])
boot_overlay(audio/xma_decoder
    [[if (result == rex::thread::WaitResult::kTimeout) {]] [[if (result != rex::thread::WaitResult::kSuccess) {
    boot::FatalExit("XMA worker nao encerrou");]]
    [[context.set_is_allocated(true);]] [[context.set_is_allocated(true);
  boot::CountXmaAllocated();]])
boot_overlay(audio/xma_context
    [[auto ret = avcodec_send_packet(]] [[boot::CountXmaPacket();
  auto ret = avcodec_send_packet(]]
    [[  return true;
}

void XmaContext::Decode(]] [[  boot::CountXmaDecoded();
  return true;
}

void XmaContext::Decode(]])
boot_overlay(system/kernel_state
    [[  app_manager_.reset();]] [[]]
    [[    dispatch_thread_running_ = false;
    dispatch_cond_.notify_all();
    dispatch_thread_->Wait(0, 0, 0, nullptr);]] [[    {
      auto lock = global_critical_region_.Acquire();
      dispatch_thread_running_ = false;
    }
    dispatch_cond_.notify_all();
    if (rex::thread::Wait(dispatch_thread_->thread(), false, std::chrono::milliseconds(1500))
        != rex::thread::WaitResult::kSuccess) boot::FatalExit("Kernel Dispatch nao encerrou");]]
    [[  // Unload through UnloadUserModule]] [[  if (boot::Closing()) boot::RequireNoWorkers();
  app_manager_.reset();
  // Unload through UnloadUserModule]]
    [[        if (dispatch_queue_.empty()) {
          dispatch_cond_.wait(global_lock);]] [[        if (dispatch_queue_.empty()) {
          dispatch_cond_.wait(global_lock, [this] { return !dispatch_thread_running_ || !dispatch_queue_.empty(); });]]
    [[  WaitForThreadsToExit(target_threads, kCooperativeExitTimeoutMs);]] [[  WaitForThreadsToExit(target_threads, kCooperativeExitTimeoutMs);
  if (boot::Closing() && dispatch_thread_running_) {
    {
      auto lock = global_critical_region_.Acquire();
      dispatch_thread_running_ = false;
    }
    dispatch_cond_.notify_all();
    if (rex::thread::Wait(dispatch_thread_->thread(), false, std::chrono::milliseconds(1500))
        != rex::thread::WaitResult::kSuccess) boot::FatalExit("Kernel Dispatch ainda ativo");
  }]]
    [[  terminating_title_.store(false, std::memory_order_release);]] [[  if (!boot::Closing()) terminating_title_.store(false, std::memory_order_release);]])

# AudioWorker usa o singleton enquanto drena o último callback do jogo.
boot_overlay(system/runtime
    [[  if (instance_ == this) {
    instance_ = nullptr;
  }]] [[]]
    [[  function_dispatcher_.reset();]] [[  if (instance_ == this) instance_ = nullptr;
  function_dispatcher_.reset();]])
