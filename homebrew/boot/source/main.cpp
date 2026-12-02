#include <switch.h>
#include "mindover_v24_profile.h"

#include <atomic>
#include <cerrno>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <memory>
#if MINDOVER_V24_PROFILE_ID == 2
#include <map>
#endif
#include <string>
#include <string_view>

#include <sys/stat.h>
#include <unistd.h>

#include <rex/audio/audio_system.h>
#include <rex/audio/switch/switch_audio_system.h>
#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/input/input_system.h>
#include <rex/kernel/init.h>
#include <rex/graphics/graphics_system.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xthread.h>
#include <rex/thread.h>
#include <rex/ui/switch_saltynx.h>
#include <spdlog/spdlog.h>

#include "crash_mom_init.h"
#include "boot_lifetime.h"
#include "config_paths_policy.h"
#include "v26_policy.h"
#include "v26_queue_metrics.h"
#include "v31_render_profile.h"
#include "gpu_dispatch_switch.h"
#include "xenos_display.h"
#include <rex/ppc/func.h>
#if MINDOVER_V24_PROFILE_ID != 3
#include "pddi/intercept.h"
#include "native/native_renderer.h"
#include "native/widescreen.h"
#include "decomp/matrices.h"
#include "effects/post_effects.h"
#endif
#if MINDOVER_V24_PROFILE_ID == 2
#include "input/native_controllers.h"
#include "input/players.h"
#include "players/more_players.h"
#include "players/switch_prelaunch.h"
#endif
extern "C" void BootStopTimerQueue();

REXCVAR_DEFINE_BOOL(mindover_v26_queue_metrics, true, "MindOver-NX",
                    "Aggregate Vulkan queue wait and hold times every 300 native frames")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
REXCVAR_DEFINE_STRING(mindover_log_level, "info", "MindOver-NX/Logging",
                      "Log verbosity written to SD (info, warn, error, debug, trace); info avoids per-frame SD flushes")
    .lifecycle(rex::cvar::Lifecycle::kHotReload);

#if MINDOVER_V24_PROFILE_ID != 3
REXCVAR_DEFINE_INT32(mindover_v31_render_profile, 0, "MindOver-NX/Performance",
                     "Renderer profile: 0=720p/original 2x MSAA, 1=480p/no MSAA, 2=360p/no MSAA; restart required")
    .range(0, 2)
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
#endif

#if MINDOVER_V24_PROFILE_ID == 3
// The emulated build has no NativeRenderer translation unit to define this
// launch selector. Keep the TOML contract available so profile mismatches are
// still rejected instead of being silently ignored.
REXCVAR_DEFINE_STRING(mindover_renderer, "emulated", "MindOver-NX",
                      "Renderer compiled into this Switch executable; restart required")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
#endif

extern "C" {
extern u32 __nx_applet_exit_mode;
void __libnx_exit(int rc) __attribute__((noreturn));
void RexSwitchRegisterCurrentThread(void);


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
void RexBootGetEngineStats(RexBootEngineStats* out);
}

namespace {
std::atomic<uint64_t> swap_entered{0}, swap_returned{0}, draw_entered{0};
std::atomic<bool> native_output_enabled{false};
}
#if MINDOVER_V24_PROFILE_ID != 3
// Observers observe renderer-specific calls without replacing guest functions.
void CountPddiCall(pddi::FnId fn, PPCContext&, uint8_t*, bool returning) {
  if (fn == pddi::kFn_82433510) {
    if (returning) swap_returned.fetch_add(1, std::memory_order_relaxed);
    else swap_entered.fetch_add(1, std::memory_order_relaxed);
  } else if (fn == pddi::kFn_82430878 && !returning) {
    draw_entered.fetch_add(1, std::memory_order_relaxed);
  }
}
#else
// The original/emulated comparison profile retains the V20 counter wrappers.
extern "C" REX_FUNC(__imp__sub_82433510);
extern "C" REX_FUNC(sub_82433510) {
  swap_entered.fetch_add(1, std::memory_order_relaxed);
  __imp__sub_82433510(ctx, base);
  swap_returned.fetch_add(1, std::memory_order_relaxed);
}
extern "C" REX_FUNC(__imp__sub_82430878);
extern "C" REX_FUNC(sub_82430878) {
  draw_entered.fetch_add(1, std::memory_order_relaxed);
  __imp__sub_82430878(ctx, base);
}
#endif

extern "C" void RexSwitchSetNativeOutputEnabled(bool enabled) {
  native_output_enabled.store(enabled, std::memory_order_release);
}

extern "C" bool RexSwitchNativeOutputEnabled() {
  return native_output_enabled.load(std::memory_order_acquire);
}

namespace {

#if MINDOVER_V24_PROFILE_ID == 2
const char* kBootDirRaw = "sdmc:/switch/mindover-nx-expanded";
const char* kLogPathRaw = "sdmc:/switch/mindover-nx-expanded/boot.log";
const char* kRexLogPathRaw = "sdmc:/switch/mindover-nx-expanded/rexglue.log";
#elif MINDOVER_V24_PROFILE_ID == 3
const char* kBootDirRaw = "sdmc:/switch/mindover-nx-emulated";
const char* kLogPathRaw = "sdmc:/switch/mindover-nx-emulated/boot.log";
const char* kRexLogPathRaw = "sdmc:/switch/mindover-nx-emulated/rexglue.log";
#else
const char* kBootDirRaw = "sdmc:/switch/mindover-nx";
const char* kLogPathRaw = "sdmc:/switch/mindover-nx/boot.log";
const char* kRexLogPathRaw = "sdmc:/switch/mindover-nx/rexglue.log";
#endif
const char* kGameDirRaw = "sdmc:/switch/mindover-nx/game";
const char* kLegacyGameDirRaw = "sdmc:/switch/mindover-nx-boot/game";
const char* kUserDirRaw = "sdmc:/switch/mindover-nx/user";
const char* kLegacyUserDirRaw = "sdmc:/switch/mindover-nx-boot/user";
const char* kCacheDirRaw = "sdmc:/switch/mindover-nx/cache";
const char* kLegacyCacheDirRaw = "sdmc:/switch/mindover-nx-boot/cache";
const char* kConfigPathRaw = "sdmc:/switch/mindover-nx/mindover-nx.toml";
const char* kLegacyConfigPathRaw = "sdmc:/switch/mindover-nx-boot/mindover-nx.toml";

constexpr uint64_t kMinRequiredHeapBytes = 512ULL * 1024ULL * 1024ULL;

FILE* g_log = nullptr;
bool g_console_active = true;
bool g_vulkan_window_open = false;


void LogLine(const char* tag, const char* msg) {
  u64 tick = armGetSystemTick();
  if (g_console_active) {
    std::printf("[%s] %s\n", tag, msg);
    consoleUpdate(nullptr);
  }
  if (g_log) {
    std::fprintf(g_log, "[tick=%" PRIu64 "] [%s] %s\n", tick, tag, msg);
    std::fflush(g_log);
    fsync(fileno(g_log));
  }
}

bool EnsureDirectory(const std::string& path) {
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    return std::filesystem::is_directory(path, ec);
  }
  return std::filesystem::create_directories(path, ec);
}

void OpenBootLog(const std::string& boot_dir, const std::string& log_path) {
  EnsureDirectory("/switch");
  EnsureDirectory(boot_dir);
  g_log = std::fopen(log_path.c_str(), "ab");
  if (!g_log) {
    g_log = std::fopen(kLogPathRaw, "ab");
  }
  if (g_log) {
    std::fprintf(g_log, "\n=== MindOver-NX v1.0.0 profile=%.*s sessao tick=%" PRIu64 " ===\n",
                 static_cast<int>(mindover::v24::BuildProfileName().size()),
                 mindover::v24::BuildProfileName().data(), armGetSystemTick());
    std::fflush(g_log);
    fsync(fileno(g_log));
  }
}

bool CreateDefaultPerformanceConfig(const std::string& path) {
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) return !ec;
  if (ec) return false;
  std::ofstream config(path, std::ios::out | std::ios::binary | std::ios::trunc);
  if (!config) return false;
  config << "# MindOver-NX v1.0.0: renderer nativo Vulkan PDDI e perfil de qualidade 720p+MSAA2x.\n"
            "# Edite ou remova este arquivo para reverter/ajustar os valores.\n"
            "# A janela de apresentacao permanece em 1280x720; o jogo recebe 854x480.\n"
            "# mindover_skip_boot_movies=false restaura os quatro filmes de abertura.\n"
            "# mindover_v31_render_profile: 0=720p/2x (V29), 1=480p/sem AA, 2=360p/sem AA.\n"
            "# v31_native_pddi_authority=false restaura os Clear/Resolve legados do Xenos.\n"
            "# readback_resolve=true ou debug_native_emulated_resolves=true mantem o caminho Xenos.\n"
            "# mindover_skip_shadow_volumes=true e um teste visual reversivel; omite volumes de sombra.\n"
            "# native_shadow_caps=false usa a implementacao PPC original para as caps.\n"
            "# Valores explicitos render_resolution/anti_aliasing continuam tendo precedencia.\n"
            "# render_target_path_vulkan=\"fbo\" e apenas comparacao: FSI e o caminho funcional conhecido.\n"
            "# mindover_gpu_timestamp_period_ns=0 usa o periodo informado pelo driver NVK.\n"
            "# vulkan_submit_on_primary_buffer_end=true restaura a politica de submissao V15.\n"
            "# vulkan_wait_latest_submission_fence=false restaura espera coletiva de fences (V16).\n"
            "# render_target_path_vulkan=\"fbo\" e a rota anterior, mas teve falha visual; use apenas em comparacao isolada.\n"
            "# O perfil de log mostra qual conjunto de hooks foi compilado neste NRO.\n"
            "# mindover_renderer deve corresponder ao renderer compilado neste executavel.\n";
  config << "mindover_renderer = \"" << mindover::v24::RendererName() << "\"\n"
         << "video_mode_width = 854\n"
         << "video_mode_height = 480\n"
         << "present_esperar_adquisicion_en_cpu = false\n"
         << "present_refresco_sellado_perezoso = true\n"
         << "mindover_v26_queue_metrics = true\n"
         << "mindover_log_level = \"info\"\n"
         << "mindover_skip_boot_movies = true\n"
         << "native_resolve_batch = true\n"
         << "v28_xenos_dead_draws = true\n"
         << "v28_native_prune = true\n"
         << "v28_xenos_clear_reuse = true\n"
         << "v28_overlap_plan = true\n"
         << "v28_nvk_min_retire = false\n";
#if MINDOVER_V24_PROFILE_ID != 3
  config << "mindover_v31_render_profile = 0\n";
#endif
  config.flush();
  return config.good();
}

void CloseBootLog() {
  if (g_log) {
    std::fflush(g_log);
    fsync(fileno(g_log));
    std::fclose(g_log);
    g_log = nullptr;
  }
}

void WaitForPlus(PadState& pad) {
  if (g_console_active) {
    std::printf("\nPressione + para sair.\n");
    consoleUpdate(nullptr);
  }
  while (appletMainLoop()) {
    padUpdate(&pad);
    u64 kDown = padGetButtonsDown(&pad);
    if (kDown & HidNpadButton_Plus) {
      break;
    }
    svcSleepThread(16'000'000ULL);
  }
}

void LogPeriodicDiagnostics(uint32_t seconds) {
  RexBootEngineStats eng{};
  RexBootGetEngineStats(&eng);

  u64 used_mem = 0;
  svcGetInfo(&used_mem, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);

  char buf[512];
  std::snprintf(buf, sizeof(buf), "t=%us mem_mib=%" PRIu64,
                seconds, used_mem >> 20);
  LogLine("DIAG", buf);
  std::snprintf(buf, sizeof(buf),
                "ENGINE cmdbuf=%" PRIu64 " swap=%" PRIu64 " ringkick=%" PRIu64
                " snd_sub=%" PRIu64 " set_disp=%" PRIu64 " disp_info=%" PRIu64
                " irq_cb=%" PRIu64 " xma_nocctx=%" PRIu64,
                eng.cmdbuf, eng.swap, eng.ring_kick, eng.snd_submit, eng.set_disp,
                eng.disp_info, eng.irq_cb, eng.xma_nocctx);
  LogLine("DIAG", buf);
  std::snprintf(buf, sizeof(buf), "PDDI swap_in=%" PRIu64 " swap_out=%" PRIu64 " draw_in=%" PRIu64,
                swap_entered.load(), swap_returned.load(), draw_entered.load());
  LogLine("DIAG", buf);
  uint64_t contexts, packets, frames;
  boot::ReadXma(contexts, packets, frames);
  std::snprintf(buf, sizeof(buf), "VULKAN presenter=%d | XMA allocated=%" PRIu64
                " packet_attempt=%" PRIu64 " decoded=%" PRIu64,
                g_vulkan_window_open ? 1 : 0, contexts, packets, frames);
  LogLine("DIAG", buf);
}
}  // namespace

namespace {
// libnx 4.12.0: _appletSelfExit, ISelfController command 0.
// Preserva os serviços ainda utilizados por workers até o encerramento pelo SO.
[[noreturn]] void ExitApplicationProcess() {
  Service* self = appletGetServiceSession_SelfController();
  if (serviceIsActive(self) && R_SUCCEEDED(serviceDispatch(self, 0))) {
    for (;;) svcSleepThread(1'000'000'000);
  }
  svcExitProcess();
}
}
namespace boot {
void FatalExit(const char* reason) {
  LogLine("SAIDA-PROCESSO", reason);
  ExitApplicationProcess();
}
}

namespace {
UEvent shutdown_complete;
Thread shutdown_guard;
void ShutdownDeadline(void*) {
  if (R_FAILED(waitSingle(waiterForUEvent(&shutdown_complete), 12'000'000'000ULL))) ExitApplicationProcess();
}
}
int main(int argc, char* argv[]) {
  RexSwitchRegisterCurrentThread();

  if (argc <= 0 || argv == nullptr) {
    static char arg0[] = "MindOver-NX.nro";
    static char* dummy_argv[] = {arg0, nullptr};
    rex::cvar::Init(1, dummy_argv);
  } else {
    rex::cvar::Init(argc, argv);
  }
  consoleInit(nullptr);
  padConfigureInput(1, HidNpadStyleSet_NpadStandard);
  PadState pad;
  padInitializeDefault(&pad);

  auto path_exists = [](const std::string& p) {
    std::error_code ec;
    return std::filesystem::exists(p, ec);
  };
  const std::string boot_dir = mindover::config::NormalizeSwitchPath(kBootDirRaw);
  const std::string log_path = mindover::config::NormalizeSwitchPath(kLogPathRaw);
  const std::string rex_log_path = mindover::config::NormalizeSwitchPath(kRexLogPathRaw);
  const std::string game_dir = mindover::config::SelectPreferredDirByMarker(
      kGameDirRaw, kLegacyGameDirRaw, "default.xex", path_exists);
  const std::string user_dir = mindover::config::SelectExistingOrPrimary(
      kUserDirRaw, kLegacyUserDirRaw, path_exists);
  const std::string cache_dir = mindover::config::SelectPreferredDirByMarker(
      kCacheDirRaw, kLegacyCacheDirRaw, "", [&](const std::string& dir) {
        return dir == mindover::config::NormalizeSwitchPath(kCacheDirRaw)
                   ? path_exists(mindover::config::NormalizeSwitchPath(kGameDirRaw) + "/default.xex")
                   : path_exists(mindover::config::NormalizeSwitchPath(kLegacyGameDirRaw) + "/default.xex");
      });
  const std::string config_path = mindover::config::SelectExistingOrPrimary(
      kConfigPathRaw, kLegacyConfigPathRaw, path_exists);

  OpenBootLog(boot_dir, log_path);

  AppletType at = appletGetAppletType();
  u64 total_mem = 0, used_mem = 0;
  svcGetInfo(&total_mem, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
  svcGetInfo(&used_mem, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
  size_t heap_ov = envGetHeapOverrideSize();

  char info_buf[512];
  std::snprintf(info_buf, sizeof(info_buf),
                "ver=1.0.0 profile=%.*s applet=%d (%s) total_mem=%" PRIu64
                " used_mem=%" PRIu64 " heap_ov=%zu",
                static_cast<int>(mindover::v24::BuildProfileName().size()),
                mindover::v24::BuildProfileName().data(),
                static_cast<int>(at),
                (at == AppletType_Application) ? "Aplicativo" : "Applet",
                total_mem, used_mem, heap_ov);
  LogLine("INIT", info_buf);

  std::snprintf(info_buf, sizeof(info_buf), "cwd=%s exe_dir=%s",
                std::filesystem::current_path().string().c_str(),
                rex::filesystem::GetExecutableFolder().string().c_str());
  LogLine("PATHS", info_buf);

  std::snprintf(info_buf, sizeof(info_buf), "game: raw='%s' -> norm='%s' (abs='%s')",
                kGameDirRaw, game_dir.c_str(),
                std::filesystem::absolute(game_dir).string().c_str());
  LogLine("PATHS", info_buf);

  std::snprintf(info_buf, sizeof(info_buf), "user='%s' cache='%s' log='%s'",
                user_dir.c_str(), cache_dir.c_str(), rex_log_path.c_str());
  LogLine("PATHS", info_buf);

  // Protecao contra Modo Applet com memoria insuficiente (< 512 MiB de heap).
  if (at != AppletType_Application || heap_ov < kMinRequiredHeapBytes) {
    LogLine("BLOQUEIO",
            "Memoria insuficiente (Modo Applet). Abra o Homebrew Menu segurando R ao iniciar um jogo (Modo Aplicativo).");
    WaitForPlus(pad);
    LogLine("SAIDA", "Boot bloqueado. Aguardando TimerQueue antes de sair.");
    BootStopTimerQueue();
    CloseBootLog();
    consoleExit(nullptr);
    return 0;
  }

  EnsureDirectory(user_dir);
  EnsureDirectory(cache_dir);

  bool game_dir_ok = EnsureDirectory(game_dir);
  std::string xex_path = game_dir + "/default.xex";
  struct stat xex_st {};
  bool xex_ok = (stat(xex_path.c_str(), &xex_st) == 0);
  std::snprintf(info_buf, sizeof(info_buf),
                "precheck: game_dir=%s xex=%s (size=%lld errno=%d)",
                game_dir_ok ? "OK" : "AUSENTE",
                xex_ok ? "OK" : "AUSENTE",
                xex_ok ? static_cast<long long>(xex_st.st_size) : 0LL,
                xex_ok ? 0 : errno);
  LogLine("PATHS", info_buf);

  try {
    rex::InitLogging(rex_log_path.c_str(), spdlog::level::info);
    spdlog::flush_on(spdlog::level::err);
  } catch (const std::exception& e) {
    std::snprintf(info_buf, sizeof(info_buf), "InitLogging excecao: %s", e.what());
    LogLine("AVISO", info_buf);
  }

  const bool config_ok = CreateDefaultPerformanceConfig(config_path);
  LogLine(config_ok ? "CONFIG" : "AVISO",
          config_ok ? "Perfil MindOver-NX v1.0.0 criado ou arquivo existente preservado."
                    : "Nao foi possivel criar o perfil MindOver-NX v1.0.0; configuracao existente ainda sera lida.");
  try {
    rex::cvar::LoadConfig(config_path);
    rex::cvar::ApplyEnvironment();
  } catch (const std::exception& e) {
    std::snprintf(info_buf, sizeof(info_buf), "Falha ao carregar perfil TOML: %s", e.what());
    LogLine("AVISO", info_buf);
  }
  {
    const std::string level_name = REXCVAR_GET(mindover_log_level);
    spdlog::level::level_enum lvl = spdlog::level::info;
    if (level_name == "trace") lvl = spdlog::level::trace;
    else if (level_name == "debug") lvl = spdlog::level::debug;
    else if (level_name == "warn") lvl = spdlog::level::warn;
    else if (level_name == "error" || level_name == "err") lvl = spdlog::level::err;
    else if (level_name == "off") lvl = spdlog::level::off;
    spdlog::set_level(lvl);
    spdlog::flush_on(lvl <= spdlog::level::debug ? lvl : spdlog::level::err);
  }
  const auto lazy_seal_source =
      rex::cvar::GetFlagSource("present_refresco_sellado_perezoso");
  const bool lazy_seal_current =
      rex::cvar::GetFlagByName("present_refresco_sellado_perezoso") == "true";
  const bool lazy_seal_defaulted = lazy_seal_source == rex::cvar::Source::kDefault;
  const bool lazy_seal_desired =
      mindover::v26::LazySealValue(!lazy_seal_defaulted, lazy_seal_current);
  const bool lazy_seal_applied =
      lazy_seal_desired == lazy_seal_current ||
      rex::cvar::SetFlagByName("present_refresco_sellado_perezoso",
                               lazy_seal_desired ? "true" : "false");
  std::snprintf(info_buf, sizeof(info_buf),
                "present_refresco_sellado_perezoso=%s origem=%u default_v26=%s aplicado=%s",
                rex::cvar::GetFlagByName("present_refresco_sellado_perezoso").c_str(),
                static_cast<unsigned>(lazy_seal_source),
                lazy_seal_defaulted ? "sim" : "nao",
                lazy_seal_applied ? "sim" : "nao");
  LogLine(lazy_seal_applied ? "OTIMIZACAO" : "FALHA", info_buf);
  mindover::v26::SetQueueMetricsEnabled(
      rex::cvar::GetFlagByName("mindover_v26_queue_metrics") == "true");
  std::snprintf(info_buf, sizeof(info_buf), "mindover_v26_queue_metrics=%s",
                rex::cvar::GetFlagByName("mindover_v26_queue_metrics").c_str());
  LogLine("PERFIL", info_buf);
  const std::string renderer_choice = rex::cvar::GetFlagByName("mindover_renderer");
  const bool renderer_profile_matches =
      mindover::v24::RendererSettingMatches(renderer_choice);
  std::snprintf(info_buf, sizeof(info_buf),
                "renderer compilado=%.*s TOML/CVar=%s compativel=%s",
                static_cast<int>(mindover::v24::RendererName().size()),
                mindover::v24::RendererName().data(),
                renderer_choice.empty() ? "<ausente>" : renderer_choice.c_str(),
                renderer_profile_matches ? "sim" : "nao");
  LogLine(renderer_profile_matches ? "PERFIL" : "FALHA", info_buf);
  // The native renderer scales every surface/resolve with render_resolution,
  // and anti_aliasing selects the MSAA sample count (render_targets.cpp).
  // The V31 profile defaults to V29-quality 720p/2x; V30 low-resolution modes
  // remain available only as explicit comparisons, not the default.
  // frame pacing. User-defined values retain precedence for both CVars.
#if MINDOVER_V24_PROFILE_ID != 3
  const int32_t fps_profile = mindover::v31::ClampProfile(REXCVAR_GET(mindover_v31_render_profile));
  const mindover::v31::RenderProfile fps_settings = mindover::v31::SettingsFor(fps_profile);
  bool render_resolution_defaulted = false;
  if (rex::cvar::GetFlagSource("render_resolution") == rex::cvar::Source::kDefault) {
    render_resolution_defaulted = rex::cvar::SetFlagByName(
        "render_resolution", std::to_string(fps_settings.height));
  }
  bool anti_aliasing_defaulted = false;
  if (rex::cvar::GetFlagSource("anti_aliasing") == rex::cvar::Source::kDefault) {
    anti_aliasing_defaulted = rex::cvar::SetFlagByName(
        "anti_aliasing", std::to_string(fps_settings.anti_aliasing));
  }
  const std::string render_resolution = rex::cvar::GetFlagByName("render_resolution");
  const std::string anti_aliasing = rex::cvar::GetFlagByName("anti_aliasing");
  static constexpr const char* kFpsProfileNames[] = {"V29-QUALITY", "V30-BALANCED", "V30-LOW-RES"};
  std::snprintf(info_buf, sizeof(info_buf),
                "V31 render profile=%d/%s render_resolution=%s (default applied=%s) anti_aliasing=%s (default applied=%s); explicit TOML values preserved",
                fps_profile, kFpsProfileNames[fps_profile], render_resolution.c_str(),
                render_resolution_defaulted ? "yes" : "no", anti_aliasing.c_str(),
                anti_aliasing_defaulted ? "yes" : "no");
  LogLine("PERFIL", info_buf);
  std::snprintf(info_buf, sizeof(info_buf),
                "V31 native PDDI authority=%s: suppress only fully recorded Xenos Clear/Resolve operations; readback modes preserve legacy commands",
                rex::cvar::GetFlagByName("v31_native_pddi_authority").c_str());
  LogLine("GRAFICO", info_buf);
  std::snprintf(info_buf, sizeof(info_buf),
                "render_resolution interno=%s origem=%u (saida Switch 1280x720)",
                render_resolution.c_str(),
                static_cast<unsigned>(rex::cvar::GetFlagSource("render_resolution")));
  LogLine("GRAFICO", info_buf);
#else
  if (rex::cvar::GetFlagSource("render_resolution") == rex::cvar::Source::kDefault) {
    rex::cvar::SetFlagByName("render_resolution", "720");
  }
  const std::string render_resolution = rex::cvar::GetFlagByName("render_resolution");
  std::snprintf(info_buf, sizeof(info_buf), "render_resolution interno=%s (renderer emulado)",
                render_resolution.c_str());
  LogLine("GRAFICO", info_buf);
#endif
  // V12 left this option enabled in the user's shared TOML. On Horizon this
  // skips the presenter's zero-timeout early acquisition and blocks the CPU on
  // every frame. Override only this one flag at runtime; keep the user's file
  // and all of its other settings untouched.
  const bool aquisicao_assincrona =
      rex::cvar::SetFlagByName("present_esperar_adquisicion_en_cpu", "false");
  LogLine(aquisicao_assincrona ? "CORRECAO" : "FALHA",
          aquisicao_assincrona
              ? "V15: aquisicao Vulkan na CPU desativada; presenter pode antecipar sem bloquear."
              : "V15: nao foi possivel aplicar override da aquisicao Vulkan na CPU.");
  bool caminho_fsi_aplicado = false;
  if (rex::cvar::GetFlagSource("render_target_path_vulkan") == rex::cvar::Source::kDefault) {
    caminho_fsi_aplicado = rex::cvar::SetFlagByName("render_target_path_vulkan", "fsi");
  }
  const std::string caminho_renderizacao =
      rex::cvar::GetFlagByName("render_target_path_vulkan");
  std::snprintf(info_buf, sizeof(info_buf), "render_target_path_vulkan=%s origem=%u",
                caminho_renderizacao.c_str(),
                static_cast<unsigned>(rex::cvar::GetFlagSource("render_target_path_vulkan")));
  LogLine(caminho_renderizacao == "fsi" ? "CORRECAO" : "AVISO", info_buf);
  if (caminho_fsi_aplicado) {
    LogLine("CORRECAO", "V15: FSI selecionado porque nenhum caminho Vulkan foi escolhido pelo usuario.");
  }
  // Batch adjacent PM4 primary buffers in one Vulkan submission by default.
  // The SDK still closes a submission at swaps and required synchronization
  // points. An explicit TOML value is respected so the V15 policy is reversible.
  bool submissao_em_lotes_aplicada = false;
  if (rex::cvar::GetFlagSource("vulkan_submit_on_primary_buffer_end") ==
      rex::cvar::Source::kDefault) {
    submissao_em_lotes_aplicada =
        rex::cvar::SetFlagByName("vulkan_submit_on_primary_buffer_end", "false");
  }
  const std::string submissao_em_lotes =
      rex::cvar::GetFlagByName("vulkan_submit_on_primary_buffer_end");
  const auto submissao_origem =
      rex::cvar::GetFlagSource("vulkan_submit_on_primary_buffer_end");
  std::snprintf(info_buf, sizeof(info_buf),
                "vulkan_submit_on_primary_buffer_end=%s origem=%u",
                submissao_em_lotes.c_str(), static_cast<unsigned>(submissao_origem));
  LogLine(submissao_em_lotes == "false" ? "OTIMIZACAO" : "PERFIL", info_buf);
  if (submissao_em_lotes_aplicada) {
    LogLine("OTIMIZACAO",
            "V16: buffers PPC primarios agrupados ate troca ou sincronizacao necessaria.");
  }
  const std::string espera_ultima_fence =
      rex::cvar::GetFlagByName("vulkan_wait_latest_submission_fence");
  const auto espera_fence_origem =
      rex::cvar::GetFlagSource("vulkan_wait_latest_submission_fence");
  std::snprintf(info_buf, sizeof(info_buf),
                "vulkan_wait_latest_submission_fence=%s origem=%u",
                espera_ultima_fence.c_str(), static_cast<unsigned>(espera_fence_origem));
  LogLine(espera_ultima_fence == "true" ? "OTIMIZACAO" : "PERFIL", info_buf);
  std::snprintf(info_buf, sizeof(info_buf), "pular filmes de abertura=%s",
                rex::cvar::GetFlagByName("mindover_skip_boot_movies").c_str());
  LogLine("PERFIL", info_buf);
#if MINDOVER_V24_PROFILE_ID != 3
  std::snprintf(info_buf, sizeof(info_buf),
                "renderer A/B: skip_shadow_volumes=%s native_shadow_caps=%s "
                "anti_aliasing=%s swap_post_effect=%s render_target_path_vulkan=%s "
                "gpu_timestamp_period_override_ns=%s",
                rex::cvar::GetFlagByName("mindover_skip_shadow_volumes").c_str(),
                rex::cvar::GetFlagByName("native_shadow_caps").c_str(),
                anti_aliasing.c_str(),
                rex::cvar::GetFlagByName("swap_post_effect").c_str(),
                rex::cvar::GetFlagByName("render_target_path_vulkan").c_str(),
                rex::cvar::GetFlagByName("mindover_gpu_timestamp_period_ns").c_str());
  LogLine("PERFIL", info_buf);
#else
  LogLine("PERFIL", "renderer A/B: renderer Vulkan nativo indisponivel neste perfil emulado.");
#endif
  std::snprintf(info_buf, sizeof(info_buf),
                "perfil efetivo: largura=%s altura=%s aquisicao_cpu=%s arquivo=%s",
                rex::cvar::GetFlagByName("video_mode_width").c_str(),
                rex::cvar::GetFlagByName("video_mode_height").c_str(),
                rex::cvar::GetFlagByName("present_esperar_adquisicion_en_cpu").c_str(),
                config_path.c_str());
  LogLine("PERFIL", info_buf);
  rex::ui::switch_saltynx::Habilitar(false);
  LogLine("PERFIL", "Integracao opcional SaltyNX/InjectServ desativada; sem dependencia de sysmodule.");

  mindover::XenosDisplay xenos_display;
  std::unique_ptr<rex::Runtime> runtime;
#if MINDOVER_V24_PROFILE_ID != 3
  std::unique_ptr<NativeRenderer> native_renderer;
#endif
  bool game_launched = false;

  try {
    LogLine("ETAPA", "Criando rex::Runtime...");
    runtime = std::make_unique<rex::Runtime>(game_dir, user_dir, "", cache_dir, "");

    rex::RuntimeConfig config;
    config.kernel_init = rex::kernel::InitializeKernel;
    config.input_factory = REX_INPUT_BACKEND(rex::input::CreateDefaultInputSystem);
    config.audio_factory = REX_AUDIO_BACKEND(rex::audio::nx::SwitchAudioSystem);
    config.tool_mode = false;

    rex::X_STATUS st = static_cast<rex::X_STATUS>(0xC0000001u);
    if (!renderer_profile_matches) {
      LogLine("FALHA", "O CVar mindover_renderer nao corresponde ao perfil compilado; codigo guest bloqueado.");
    } else if (!xenos_display.Configure(*runtime, config)) {
      LogLine("FALHA", "SwitchWindowedAppContext nao inicializou.");
    } else {
      LogLine("ETAPA", "Chamando Runtime::Setup(PPCImageConfig) [SwitchAudioSystem + XMA + Xenos/Vulkan/NVK]...");
      st = runtime->Setup(PPCImageConfig, std::move(config));
    }
    std::snprintf(info_buf, sizeof(info_buf), "Runtime::Setup retornou 0x%08X", st);
    LogLine(XSUCCEEDED(st) ? "OK" : "FALHA", info_buf);

#if MINDOVER_V24_PROFILE_ID == 2
    if (XSUCCEEDED(st)) {
      // MindOver's player/menu patches use PlayerAssignment for ownership and
      // co-op sign-in semantics. Reuse the already configured libnx-backed
      // ReXGlue InputSystem; do not start the desktop SDL controller backend.
      auto player_assignment = std::make_unique<kbm::PlayerAssignment>(
          rex::input::DeviceId::kInvalid, std::map<std::string, int>{});
      player_assignment->SetInPlayCheck([] { return more_players::InPlay(); });
      native_controllers::Start(std::move(player_assignment), nullptr, nullptr);
      LogLine("INPUT", "Atribuicao de jogadores MindOver-Recomp conectada ao InputSystem libnx do ReXGlue.");
    }
#elif MINDOVER_V24_PROFILE_ID == 1
    if (XSUCCEEDED(st)) {
      LogLine("JOGADORES", "Perfil original: sem expansao de jogadores; tabelas e funcoes guest originais permanecem ativas.");
    }
#else
    if (XSUCCEEDED(st)) {
      LogLine("JOGADORES", "Perfil emulado original: nenhuma substituicao de jogadores MindOver-Recomp esta compilada.");
    }
#endif

    if (XSUCCEEDED(st)) {
      auto* graphics = static_cast<rex::graphics::GraphicsSystem*>(runtime->graphics_system());
      mindover::boot::SetGraphicsSystem(graphics);
      // A tela do Console e o presenter Vulkan usam o NWindow principal. Fecha
      // o console antes de transferir a janela ao swapchain do presenter.
      consoleExit(nullptr);
      g_console_active = false;
      g_vulkan_window_open = xenos_display.Open(*runtime);
      LogLine(g_vulkan_window_open ? "OK" : "FALHA",
              g_vulkan_window_open ? "Presenter Vulkan conectado a NWindow." : "Presenter Vulkan nao abriu a janela do Switch.");
      if (!g_vulkan_window_open) st = static_cast<rex::X_STATUS>(0xC0000001u);
      if (g_vulkan_window_open) {
#if MINDOVER_V24_PROFILE_ID != 3
        pddi::SetObserver(pddi::kFn_82433510, &CountPddiCall);
        pddi::SetObserver(pddi::kFn_82430878, &CountPddiCall);
#endif
        std::snprintf(info_buf, sizeof(info_buf), "backend grafico compilado: %s; CVar mindover_renderer=%s",
                      mindover::v24::RendererName().data(),
                      renderer_choice.empty() ? "<ausente>" : renderer_choice.c_str());
        LogLine("GRAFICO", info_buf);
#if MINDOVER_V24_PROFILE_ID != 3
        if (mindover::v24::kUsesNativeRenderer) {
          LogLine("ETAPA", "Inicializando renderer Vulkan PDDI experimental do MindOver-Recomp...");
          native_renderer = NativeRenderer::Create(graphics->presenter(), graphics->command_processor());
          LogLine(native_renderer ? "OK" : "FALHA",
                  native_renderer ? "Renderer nativo conectado antes do Resume da thread guest."
                                  : "Renderer nativo recusou a inicializacao; perfil encerrado sem fallback silencioso.");
          if (!native_renderer) {
            RexSwitchSetNativeOutputEnabled(false);
            st = static_cast<rex::X_STATUS>(0xC0000001u);
          }
        }
#else
        LogLine("GRAFICO", "Perfil original-emulated: renderer nativo e seus hooks nao foram compilados.");
#endif
      }
    }

    if (XSUCCEEDED(st)) {
      if (!xex_ok) {
        std::snprintf(info_buf, sizeof(info_buf),
                      "default.xex ausente em %s. Runtime/VFS/512MiB validados; feche pelo HOME.",
                      xex_path.c_str());
        LogLine("PENDENTE", info_buf);
        (void)xenos_display.context().RunMainMessageLoop();
      } else {
        LogLine("ETAPA", "Chamando LoadXexImage(game:\\default.xex)...");
        st = runtime->LoadXexImage("game:\\default.xex");
        std::snprintf(info_buf, sizeof(info_buf), "LoadXexImage retornou 0x%08X", st);
        LogLine(XSUCCEEDED(st) ? "OK" : "FALHA", info_buf);

        if (XSUCCEEDED(st)) {
          LogLine("ETAPA", "Preparando hooks conforme perfil compilado antes do codigo guest...");
#if MINDOVER_V24_PROFILE_ID == 2
          const bool jogadores_prontos = switch_prelaunch::InstallAndVerify(
              [] { more_players::Install(); }, [] { return more_players::IsInstalled(); });
          if (!jogadores_prontos) {
            LogLine("FALHA", "more_players::Install nao alocou o bloco guest; thread do jogo nao sera iniciada.");
            st = static_cast<rex::X_STATUS>(0xC0000017u);  // STATUS_NO_MEMORY
          }
#else
          LogLine("JOGADORES", "Nenhum bloco guest expandido sera alocado; hooks de jogadores originais mantidos.");
#endif
#if MINDOVER_V24_PROFILE_ID != 3
          if (XSUCCEEDED(st)) {
            decomp_matrices::Install();
            post_effects::Install();
            widescreen::Install();
            LogLine("OK", "Hooks graficos PDDI (matrizes, profundidade de campo e widescreen) registrados; logica original preservada.");
          }
#else
          LogLine("PERFIL", "Sem hooks gráficos nativos; o caminho Xenos emulado mantém o fluxo original da V20.");
#endif
        }

        if (XSUCCEEDED(st)) {
          LogLine("ETAPA", "Chamando PrepareModuleLaunch...");
          auto main_thread = runtime->PrepareModuleLaunch();
          if (!main_thread) {
            LogLine("FALHA", "PrepareModuleLaunch retornou nullptr");
          } else {
            std::snprintf(info_buf, sizeof(info_buf),
                          "Thread principal pronta (handle=0x%08X). Iniciando execucao em 0x82300BA0...",
                          main_thread->handle());
            LogLine("OK", info_buf);
            if (!XSUCCEEDED(main_thread->Resume())) boot::FatalExit("Falha ao iniciar thread principal");
            game_launched = true;

            LogLine("EXEC", "Codigo do jogo em execucao. Feche a janela pelo HOME.");
            (void)xenos_display.context().RunMainMessageLoop();
            LogPeriodicDiagnostics(0);
            rex::FlushLogging();
          }
        }
      }
    }  } catch (const std::filesystem::filesystem_error& e) {
    std::snprintf(info_buf, sizeof(info_buf),
                  "filesystem_error: %s [p1=%s p2=%s]",
                  e.what(), e.path1().string().c_str(), e.path2().string().c_str());
    LogLine("EXCECAO", info_buf);
  } catch (const std::exception& e) {
    std::snprintf(info_buf, sizeof(info_buf), "std::exception: %s", e.what());
    LogLine("EXCECAO", info_buf);
  } catch (...) {
    LogLine("EXCECAO", "Excecao desconhecida capturada no main.");
  }

  if (!game_launched) {
    WaitForPlus(pad);
  }

  // O guardião não acessa stdio nem o runtime caso um join fique bloqueado.
  ueventCreate(&shutdown_complete, false);
  if (R_FAILED(threadCreate(&shutdown_guard, ShutdownDeadline, nullptr, nullptr, 0x4000, 0x2C, -2)) ||
      R_FAILED(threadStart(&shutdown_guard))) boot::FatalExit("Falha ao iniciar guarda de encerramento");
  boot::CloseAdmission();
  LogLine("SAIDA", "1/5 Fechada admissao de threads do jogo.");
  LogLine("SAIDA", "2/5 Parando e aguardando TimerQueue.");
  BootStopTimerQueue();
  if (runtime && runtime->kernel_state()) {
    LogLine("SAIDA", "3/5 TerminateTitle e barreira de vida das threads guest.");
    runtime->kernel_state()->TerminateTitle();
    if (!boot::DrainGuests()) boot::FatalExit("Thread guest pendente; kernel encerra todo o processo.");
  }
  xenos_display.Detach();
  mindover::boot::SetGraphicsSystem(nullptr);
  LogLine("SAIDA", "4/5 Runtime::Shutdown: audio, XMA, input, kernel, memoria, Vulkan/NVK.");
  if (runtime) {
    runtime.reset(); // ~Runtime executa Shutdown uma vez.
  }
  LogLine("SAIDA", "5/5 Runtime encerrado. Saindo para HOME.");
  rex::FlushLogging();
  ueventSignal(&shutdown_complete);
  threadWaitForExit(&shutdown_guard);
  threadClose(&shutdown_guard);
  CloseBootLog();
  if (g_console_active) consoleExit(nullptr);
  __nx_applet_exit_mode = 1;
  __libnx_exit(0);
}
