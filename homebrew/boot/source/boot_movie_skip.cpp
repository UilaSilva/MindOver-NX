#include <atomic>
#include <cstdint>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include "boot_movie_skip_policy.h"

// Original integration based on the public state-machine findings documented
// in MindOver-Recomp's findings/25 and findings/63; no upstream source is copied.
// This is an opt-out hook for the four boot movies only. The game
// sequencer's own completion callback advances its counter and releases the
// sequence; story movies use a different PlayerBink path and are untouched.
REXCVAR_DEFINE_BOOL(mindover_skip_boot_movies, true, "MindOver-NX",
                    "Skip only the four boot intro movies through the game's sequencer");

extern "C" REX_FUNC(__imp__sub_82188448);
extern "C" REX_FUNC(__imp__sub_821882B8);
extern "C" REX_FUNC(__imp__sub_8211B4E0);

namespace {
std::atomic_flag g_logged_movie_skip = ATOMIC_FLAG_INIT;
std::atomic_flag g_logged_title_route = ATOMIC_FLAG_INIT;
}

extern "C" REX_FUNC(sub_82188448) {
  const bool skip_boot_movies = REXCVAR_GET(mindover_skip_boot_movies);
  if (!mindover::boot::ShouldCompleteBootMovieSequence(skip_boot_movies)) {
    __imp__sub_82188448(ctx, base);
    return;
  }

  if (!g_logged_movie_skip.test_and_set(std::memory_order_relaxed)) {
    REXLOG_INFO("V15: pulando sequencia de filmes de abertura pelo callback original da engine");
  }

  // The game's completion callback takes the sequencer interface at object+28.
  // Calling it as if the current intro had ended causes the original sequence
  // to advance through all four names and perform its normal final transition.
  PPCContext completion = ctx;
  completion.r3.u32 = ctx.r3.u32 + 28;
  __imp__sub_821882B8(completion, base);
}

extern "C" REX_FUNC(sub_8211B4E0) {
  __imp__sub_8211B4E0(ctx, base);

  const uint32_t original_exit = ctx.r3.u32;
  const uint32_t selected = mindover::boot::SelectPostBootExit(
      original_exit, REXCVAR_GET(mindover_skip_boot_movies));
  if (selected != original_exit) {
    ctx.r3.u32 = selected;
    if (!g_logged_title_route.test_and_set(std::memory_order_relaxed)) {
      REXLOG_INFO("V15: saida original {} redirecionada para {}; script da engine inicia LEVEL_SELECT",
                  original_exit, selected);
    }
  }
}
