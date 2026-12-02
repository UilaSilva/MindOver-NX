// Gerado a partir de references/MindOver-Recomp/crash_mom_manifest.toml
// Stubs seguros (no-op / return false) para o boot headless inicial no Switch,
// com contadores atomicos de baixo custo para confirmar atividade da engine.
#include <atomic>
#include <cstdint>

#include <rex/ppc/context.h>
#include <rex/logging.h>
#include <rex/graphics/graphics_system.h>
#include <rex/graphics/command_processor.h>

#include "gpu_dispatch_switch.h"

using rex::ppc::Register;

namespace {
std::atomic<uint64_t> g_hook_cmdbuf{0};
std::atomic<uint64_t> g_hook_swap{0};
std::atomic<uint64_t> g_hook_set_disp{0};
std::atomic<uint64_t> g_hook_disp_info{0};
std::atomic<uint64_t> g_hook_ring_kick{0};
std::atomic<uint64_t> g_hook_irq_cb{0};
std::atomic<uint64_t> g_hook_snd_submit{0};
std::atomic<uint64_t> g_hook_xma_nocctx{0};
std::atomic<rex::graphics::GraphicsSystem*> g_graphics_system{nullptr};
}  // namespace

void mindover::boot::SetGraphicsSystem(rex::graphics::GraphicsSystem* graphics) {
  g_graphics_system.store(graphics, std::memory_order_release);
}

extern "C" {
struct RexBootEngineStats {
  uint64_t cmdbuf;
  uint64_t swap;
  uint64_t set_disp;
  uint64_t disp_info;
  uint64_t ring_kick;
  uint64_t irq_cb;
  uint64_t snd_submit;
  uint64_t xma_nocctx;
};

void RexBootGetEngineStats(RexBootEngineStats* out) {
  if (!out) {
    return;
  }
  out->cmdbuf = g_hook_cmdbuf.load(std::memory_order_relaxed);
  out->swap = g_hook_swap.load(std::memory_order_relaxed);
  out->set_disp = g_hook_set_disp.load(std::memory_order_relaxed);
  out->disp_info = g_hook_disp_info.load(std::memory_order_relaxed);
  out->ring_kick = g_hook_ring_kick.load(std::memory_order_relaxed);
  out->irq_cb = g_hook_irq_cb.load(std::memory_order_relaxed);
  out->snd_submit = g_hook_snd_submit.load(std::memory_order_relaxed);
  out->xma_nocctx = g_hook_xma_nocctx.load(std::memory_order_relaxed);
}
}

void CoopCameraDistance(Register&, Register&) {  }
void CoopCameraZoneActive(Register&, Register&) {  }
bool CrashMomConsoleSystemVersion(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomConsoleSystemVersion"); } return false; }
bool CrashMomConsoleVideoFlags(Register&, Register&, Register&, Register&, Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomConsoleVideoFlags"); } return false; }
bool CrashMomConsoleVideoMode(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomConsoleVideoMode"); } return false; }
bool CrashMomDriverClockGating(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverClockGating"); } return false; }
bool CrashMomDriverDisplayGamma(Register&, Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverDisplayGamma"); } return false; }
bool CrashMomDriverDisplayInfo(Register&) { g_hook_disp_info.fetch_add(1, std::memory_order_relaxed); static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverDisplayInfo"); } return false; }
bool CrashMomDriverGpuIdentifierAddress(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverGpuIdentifierAddress"); } return false; }
bool CrashMomDriverHsioTraining(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverHsioTraining"); } return false; }
bool CrashMomDriverInitializeEngines(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverInitializeEngines"); } return false; }
bool CrashMomDriverInterruptCallback(Register& r3, Register& r4) {
  g_hook_irq_cb.fetch_add(1, std::memory_order_relaxed);
  auto* graphics = g_graphics_system.load(std::memory_order_acquire);
  if (!graphics) return false;
  graphics->SetInterruptCallback(r3.u32, r4.u32);
  return true;
}
bool CrashMomDriverNotificationRoutines(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverNotificationRoutines"); } return false; }
bool CrashMomDriverPersistDisplay(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverPersistDisplay"); } return false; }
bool CrashMomDriverRPtrWriteBack(Register& r3, Register& r4) {
  auto* graphics = g_graphics_system.load(std::memory_order_acquire);
  if (!graphics) return false;
  graphics->EnableReadPointerWriteBack(r3.u32, r4.u32);
  return true;
}
bool CrashMomDriverRetrainEdram(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverRetrainEdram"); } return false; }
bool CrashMomDriverRetrainEdramWorker(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverRetrainEdramWorker"); } return false; }
bool CrashMomDriverRingBuffer(Register& r3, Register& r4) {
  auto* graphics = g_graphics_system.load(std::memory_order_acquire);
  if (!graphics) return false;
  graphics->InitializeRingBuffer(r3.u32, r4.u32);
  return true;
}
bool CrashMomDriverScalerCommands(Register&, Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverScalerCommands"); } return false; }
bool CrashMomDriverSetDisplayMode(Register&) { g_hook_set_disp.fetch_add(1, std::memory_order_relaxed); static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverSetDisplayMode"); } return false; }
bool CrashMomDriverShutdownEngines(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverShutdownEngines"); } return false; }
bool CrashMomDriverSwap(Register&, Register&, Register&, Register&) { g_hook_swap.fetch_add(1, std::memory_order_relaxed); static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverSwap"); } return false; }
bool CrashMomDriverSystemCommandBuffer(Register&, Register&) { g_hook_cmdbuf.fetch_add(1, std::memory_order_relaxed); static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverSystemCommandBuffer"); } return false; }
bool CrashMomDriverVideoFlags(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverVideoFlags"); } return false; }
bool CrashMomDriverVideoMode(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(bool->false): CrashMomDriverVideoMode"); } return false; }
void CrashMomFrameLimiter(Register&) {  }
void CrashMomFrameStep(Register&) {  }
void CrashMomMoveByMinimum(Register&, Register&) {  }
bool CrashMomNameEntryRoom(Register&) { return false; }
bool CrashMomNotifyPosition(Register&) { return false; }
void CrashMomPassDelta(Register&) {  }
void CrashMomPathMoveMinimum(Register&) {  }
void CrashMomPermanentAfterLevel(Register&) {  }
void CrashMomPlatformMoveMinimum(Register&, Register&) {  }
bool CrashMomRingKick(Register& r29) {
  ++g_hook_ring_kick;
  auto* graphics = g_graphics_system.load(std::memory_order_acquire);
  auto* processor = graphics ? graphics->command_processor() : nullptr;
  if (!processor) return false;
  processor->UpdateWritePointer(r29.u32);
  return true;
}
bool CrashMomSoundCategoryVolume(Register&, Register&) { return false; }
bool CrashMomSoundRegister(Register&, Register&) { return false; }
bool CrashMomSoundSubmit(Register&, Register&) { g_hook_snd_submit.fetch_add(1, std::memory_order_relaxed); return false; }
bool CrashMomSoundUnregister(Register&) { return false; }
bool CrashMomSoundVolumeChanges(Register&, Register&) { return false; }
void CrashMomTiltSliceStep(Register&, Register&) {  }
void CrashMomVsyncMode(Register&) {  }
bool CrashMomXmaNoContext(Register&) { g_hook_xma_nocctx.fetch_add(1, std::memory_order_relaxed); return false; }
void D3DRingSecondarySize(Register&) { static std::atomic_flag logged{}; if (!logged.test_and_set(std::memory_order_relaxed)) { REXLOG_INFO("hook(void): D3DRingSecondarySize"); } }
void LanguageVoiceFolder(Register&) {  }
bool MenuInputPlayerLoop(Register&) { return false; }
void MorePlayersActorClearBase(Register&, Register&) {  }
bool MorePlayersActorGuard(Register&) { return false; }
bool MorePlayersActorGuardAlways(Register&) { return false; }
void MorePlayersActorRead(Register&, Register&) {  }
void MorePlayersActorSlot(Register&, Register&) {  }
void MorePlayersBarrierNearest(Register&, Register&) {  }
void MorePlayersByte127Store(Register&) {  }
void MorePlayersComboMeterOf(Register&, Register&) {  }
void MorePlayersCounterPosition(Register&) {  }
void MorePlayersCounterStarSize(Register&) {  }
void MorePlayersCounterTextScale(Register&, Register&) {  }
void MorePlayersDebugMaskState(Register&, Register&, Register&, Register&) {  }
void MorePlayersDropOutPath(Register&, Register&) {  }
void MorePlayersFlagsBase(Register&) {  }
void MorePlayersFloatBase(Register&) {  }
void MorePlayersFocusCheck(Register&) {  }
void MorePlayersHudNameCoOp(Register&, Register&) {  }
void MorePlayersHudNameCount(Register&, Register&) {  }
void MorePlayersHudNameCounter(Register&, Register&) {  }
void MorePlayersHudNameMultiplier(Register&, Register&) {  }
void MorePlayersHudNameMultiplierFx(Register&, Register&) {  }
void MorePlayersHudPosition(Register&) {  }
void MorePlayersInteractionAnyone(Register&) {  }
void MorePlayersInteractionLast(Register&) {  }
bool MorePlayersJoinPick(Register&, Register&) { return false; }
void MorePlayersListA(Register&, Register&) {  }
void MorePlayersListB(Register&, Register&) {  }
void MorePlayersLoopChar16(Register&, Register&) {  }
void MorePlayersLoopChar24(Register&, Register&) {  }
bool MorePlayersLoopEnd16(Register&) { return false; }
bool MorePlayersLoopEnd24(Register&) { return false; }
bool MorePlayersLoopEndPlayer(Register&) { return false; }
void MorePlayersLoopTitan16(Register&, Register&) {  }
void MorePlayersLoopTitan24(Register&, Register&) {  }
void MorePlayersMarkerColour(Register&, Register&) {  }
void MorePlayersMarkerPicture(Register&, Register&) {  }
void MorePlayersMaskMessage(Register&, Register&) {  }
void MorePlayersMojoFlightHeight(Register&, Register&) {  }
void MorePlayersMojoFlightSide(Register&, Register&) {  }
void MorePlayersMojoFlightToHud(Register&, Register&, Register&, Register&, Register&) {  }
void MorePlayersMultiplierRead(Register&, Register&) {  }
void MorePlayersOffScreenGate(Register&) {  }
void MorePlayersPointer128Load(Register&) {  }
void MorePlayersPointer128Store(Register&, Register&) {  }
void MorePlayersReticleBase(Register&, Register&) {  }
void MorePlayersReticleBaseFrom52(Register&, Register&) {  }
bool MorePlayersReticleCharacter(Register&, Register&) { return false; }
void MorePlayersReticleColour(Register&, Register&) {  }
void MorePlayersReticleFlashColour(Register&, Register&) {  }
void MorePlayersReticlePlus4(Register&, Register&) {  }
void MorePlayersReticlePlus4From52(Register&, Register&) {  }
void MorePlayersStartStateBase(Register&) {  }
bool MorePlayersTitanGuard(Register&) { return false; }
void MorePlayersTitanRead(Register&, Register&) {  }
void MorePlayersTitanSlot(Register&, Register&) {  }
void MorePlayersTitanStoreBase(Register&, Register&) {  }
void MorePlayersTreeOtherInGame(Register&, Register&) {  }
void MorePlayersTriggerAnyone(Register&) {  }
void MorePlayersTriggerFocus(Register&, Register&) {  }
void MovieDialogueLanguage(Register&) {  }
void OutfitsChestNextPage(Register&, Register&) {  }
void OutfitsChestOpen(Register&) {  }
void OutfitsPreviewCharacter(Register&, Register&) {  }
