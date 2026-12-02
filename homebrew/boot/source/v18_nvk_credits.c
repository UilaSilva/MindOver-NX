#include <stdint.h>
#include <switch.h>
#include "nouveau/horizon/nouveau_horizon.h"

#include <stdatomic.h>


extern bool MindoverNvkMinRetire(void);
extern bool MindoverNvkEntryCredits(void);
extern void RexSwitchPerfAdd(unsigned, uint64_t);

extern enum nouveau_horizon_status __real_nouveau_horizon_device_create(
    struct nouveau_horizon_runtime *, const struct nouveau_horizon_device_create_info *,
    struct nouveau_horizon_device **);

enum nouveau_horizon_status __wrap_nouveau_horizon_device_create(
    struct nouveau_horizon_runtime *rt, const struct nouveau_horizon_device_create_info *info,
    struct nouveau_horizon_device **out) {
   if (!info) return __real_nouveau_horizon_device_create(rt, info, out);
   struct nouveau_horizon_device_create_info timed = *info;
   timed.enable_timing = true;
   return __real_nouveau_horizon_device_create(rt, &timed, out);
}

extern enum nouveau_horizon_status __real_nouveau_horizon_channel_submit(
    struct nouveau_horizon_channel *, enum nouveau_horizon_completion_mode,
    struct nouveau_horizon_fence *);

enum nouveau_horizon_status __wrap_nouveau_horizon_channel_submit(
    struct nouveau_horizon_channel *channel, enum nouveau_horizon_completion_mode mode,
    struct nouveau_horizon_fence *fence) {
   static atomic_uint sequence;
   if (!channel || (atomic_fetch_add_explicit(&sequence, 1, memory_order_relaxed) & 15u))
      return __real_nouveau_horizon_channel_submit(channel, mode, fence);
   struct nouveau_horizon_channel_stats before, after;
   nouveau_horizon_channel_get_stats(channel, &before);
   enum nouveau_horizon_status status = __real_nouveau_horizon_channel_submit(channel, mode, fence);
   nouveau_horizon_channel_get_stats(channel, &after);
   RexSwitchPerfAdd(59, 1);
   RexSwitchPerfAdd(60, after.inflight_credit_wait_ns - before.inflight_credit_wait_ns);
   RexSwitchPerfAdd(61, after.resource_recovery_wait_ns - before.resource_recovery_wait_ns);
   RexSwitchPerfAdd(62, after.inflight_entry_watermark_waits - before.inflight_entry_watermark_waits);
   RexSwitchPerfAdd(63, after.inflight_submission_watermark_waits - before.inflight_submission_watermark_waits);
   return status;
}
extern enum nouveau_horizon_status __real_nouveau_horizon_channel_create(
    struct nouveau_horizon_device *, const struct nouveau_horizon_channel_create_info *,
    struct nouveau_horizon_channel **);

enum nouveau_horizon_status __wrap_nouveau_horizon_channel_create(
    struct nouveau_horizon_device *device, const struct nouveau_horizon_channel_create_info *info,
    struct nouveau_horizon_channel **out) {
   if (!info || info->inflight_entry_high_watermark ||
       info->mapped_completion_mode != NOUVEAU_HORIZON_MAPPED_COMPLETION_GM20B_3D_SUBCHANNEL_0 ||
       !MindoverNvkEntryCredits())
      return __real_nouveau_horizon_channel_create(device, info, out);

   // Limit projected outstanding entries to the capacity allocated by libnx.
   // The ledger polls mapped completion before evaluating the projection.
   struct nouveau_horizon_channel_create_info bounded = *info;
   bounded.inflight_entry_high_watermark = GPFIFO_QUEUE_SIZE;
   bounded.inflight_entry_low_watermark = GPFIFO_QUEUE_SIZE - 1;
   if (MindoverNvkMinRetire() && !bounded.inflight_submit_low_watermark) {
      const uint32_t high = bounded.inflight_submit_high_watermark ?
         bounded.inflight_submit_high_watermark : V28_MESA_SUBMIT_LIMIT;
      if (high > 1) bounded.inflight_submit_low_watermark = high - 1;
   }
   return __real_nouveau_horizon_channel_create(device, &bounded, out);
}
