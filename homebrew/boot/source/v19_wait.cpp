#include <switch.h>
#include <rex/cvar.h>
#include <rex/ppc/func.h>
#include <rex/ppc/context.h>

REXCVAR_DEFINE_BOOL(mindover_wait_backoff, true, "CrashMoM", "Sleep briefly during repeated D3D swap fence polls");
extern "C" REX_FUNC(__imp__sub_8230A158);
extern "C" REX_FUNC(sub_8230A158) {
  const bool swap_poll = ctx.lr == 0x82309250;
  __imp__sub_8230A158(ctx, base);
  if (!swap_poll || !REXCVAR_GET(mindover_wait_backoff)) return;
  static thread_local unsigned polls;
  if (!ctx.r3.u32) polls = 0;
  else if (++polls == 16) {
    polls = 0;
    svcSleepThread(50000);
  }
}
