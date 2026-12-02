// Host verification and stress test for Horizon GPFIFO reservation and
// nvkmd-switch batch execution/splitting invariants (MindOver-NX v1.0.0).

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

namespace {

constexpr uint32_t kGpfifoQueueSize = 0x800u; // 2048
constexpr uint32_t kFinalSkid = 4u;
constexpr uint32_t kMaxExecBatch = 64u;
constexpr uint32_t kClientWaitSlices = 63u;

enum class Status {
   kSuccess = 0,
   kInvalidArg,
   kNoSpace,
};

struct ExecItem {
   bool incomplete = false;
};

struct SimChannel {
   bool mapped_completion_enabled = false;
   bool total_order_channels = false;
   bool global_fence_valid = false;
   uint64_t global_channel_id = 0;
   uint64_t id = 1;

   uint32_t num_entries = 0;
   bool pending_work = false;
   bool cache_acquire_emitted = false;
   uint64_t pending_wait_slices = 0;
   uint64_t submit_count = 0;
   uint64_t exec_entries_total = 0;
   std::vector<bool> entry_incomplete;

   uint32_t submit_tail_entries() const {
      return mapped_completion_enabled ? 2u : 1u;
   }

   uint32_t submit_order_entry() const {
      return total_order_channels ? 1u : 0u;
   }

   Status reserve_entries(uint32_t entries, uint32_t tail_entries) const {
      const uint64_t required =
         uint64_t(num_entries) + entries + tail_entries + kFinalSkid;
      return required <= kGpfifoQueueSize ? Status::kSuccess : Status::kNoSpace;
   }

   Status reserve_queued(uint32_t entries, uint32_t extra_tail = 0) const {
      const uint32_t submit_reserve = submit_tail_entries() + submit_order_entry();
      return reserve_entries(entries, extra_tail + submit_reserve);
   }

   Status append(uint32_t tail_entries, bool consume_reserved, bool incomplete = false) {
      if (consume_reserved) {
         if (uint64_t(num_entries) + 1 + tail_entries > kGpfifoQueueSize) {
            return Status::kNoSpace;
         }
      } else {
         if (reserve_queued(1u, tail_entries) != Status::kSuccess) {
            return Status::kNoSpace;
         }
      }
      num_entries += 1u;
      entry_incomplete.push_back(incomplete);
      assert(num_entries <= kGpfifoQueueSize);
      return Status::kSuccess;
   }

   Status enqueue_wait(bool prepend = false) {
      if (!prepend) {
         if (reserve_queued(1u) != Status::kSuccess) {
            return Status::kNoSpace;
         }
      }
      uint32_t free_slice = kClientWaitSlices;
      if (prepend) {
         if (pending_wait_slices & (1ULL << 63)) return Status::kNoSpace;
         free_slice = 63;
      } else {
         for (uint32_t s = 0; s < kClientWaitSlices; ++s) {
            if ((pending_wait_slices & (1ULL << s)) == 0) {
               free_slice = s;
               break;
            }
         }
         if (free_slice >= kClientWaitSlices) return Status::kNoSpace;
      }
      Status st = append(prepend ? 1u : 0u, true, false);
      if (st != Status::kSuccess) return st;
      pending_wait_slices |= (1ULL << free_slice);
      pending_work = true;
      return Status::kSuccess;
   }

   Status full_barrier() {
      Status st = reserve_queued(3u);
      if (st != Status::kSuccess) return st;
      assert(append(2u, true) == Status::kSuccess);
      assert(append(1u, true) == Status::kSuccess);
      assert(append(0u, true) == Status::kSuccess);
      pending_work = true;
      return Status::kSuccess;
   }

   Status exec(const std::vector<ExecItem>& execs) {
      for (size_t i = 0; i < execs.size(); ++i) {
         if (execs[i].incomplete && i + 1 == execs.size()) {
            return Status::kInvalidArg;
         }
      }
      if (execs.empty()) return Status::kSuccess;

      const uint32_t acquire = cache_acquire_emitted ? 0u : 2u;
      Status st = reserve_queued(uint32_t(execs.size()) + acquire);
      if (st != Status::kSuccess) return st;

      if (!cache_acquire_emitted) {
         assert(append(1u, true) == Status::kSuccess);
         assert(append(0u, true) == Status::kSuccess);
         cache_acquire_emitted = true;
      }
      for (const ExecItem& e : execs) {
         st = append(e.incomplete ? 1u : 0u, true, e.incomplete);
         assert(st == Status::kSuccess);
         pending_work = true;
         exec_entries_total++;
      }
      return Status::kSuccess;
   }

   Status submit() {
      if (!pending_work) return Status::kSuccess;
      // Last queued entry must not be incomplete when submitting a batch.
      if (!entry_incomplete.empty()) {
         assert(!entry_incomplete.back());
      }

      const uint32_t tail = submit_tail_entries();
      const bool needs_order_wait =
         total_order_channels && global_fence_valid && global_channel_id != id;

      Status st = reserve_entries((needs_order_wait ? 1u : 0u) + tail, 0u);
      if (st != Status::kSuccess) return st;

      if (needs_order_wait) {
         st = enqueue_wait(true);
         if (st != Status::kSuccess) return st;
      }

      st = reserve_entries(tail, 0u);
      if (st != Status::kSuccess) return st;

      assert(append(mapped_completion_enabled ? 1u : 0u, true) == Status::kSuccess);
      if (mapped_completion_enabled) {
         assert(append(0u, true) == Status::kSuccess);
      }
      assert(num_entries <= kGpfifoQueueSize);

      num_entries = 0;
      entry_incomplete.clear();
      pending_wait_slices = 0;
      pending_work = false;
      cache_acquire_emitted = false;
      submit_count++;
      return Status::kSuccess;
   }
};

Status run_ctx_exec(SimChannel& ch, const std::vector<ExecItem>& execs) {
   uint32_t first = 0;
   const uint32_t exec_count = uint32_t(execs.size());
   while (first < exec_count) {
      uint32_t count = std::min(kMaxExecBatch, exec_count - first);
      while (first + count < exec_count && execs[first + count - 1].incomplete) {
         count++;
      }
      std::vector<ExecItem> slice(execs.begin() + first, execs.begin() + first + count);
      Status st = ch.exec(slice);
      if (st == Status::kNoSpace) {
         st = ch.submit();
         if (st != Status::kSuccess) return st;
         st = ch.exec(slice);
         if (st == Status::kNoSpace && count > 1) {
            uint32_t split_count = 0;
            for (uint32_t k = std::min(count - 1, kMaxExecBatch); k > 0; --k) {
               if (!execs[first + k - 1].incomplete) {
                  split_count = k;
                  break;
               }
            }
            if (split_count > 0) {
               count = split_count;
               std::vector<ExecItem> sub(execs.begin() + first, execs.begin() + first + count);
               st = ch.exec(sub);
            }
         }
      }
      if (st != Status::kSuccess) return st;
      first += count;
   }
   return Status::kSuccess;
}

void test_old_bug_boundary_now_impossible() {
   for (bool mapped : {false, true}) {
      for (bool total_order : {false, true}) {
         SimChannel ch;
         ch.mapped_completion_enabled = mapped;
         ch.total_order_channels = total_order;
         ch.global_fence_valid = total_order;
         ch.global_channel_id = 99;

         // Exact capacity from empty channel:
         // 2048 - 4(skid) - 2(acquire) - tail(1/2) - order(0/1)
         const uint32_t max_user = kGpfifoQueueSize - kFinalSkid - 2u -
                                   (mapped ? 2u : 1u) - (total_order ? 1u : 0u);
         std::vector<ExecItem> exact(max_user);
         assert(ch.exec(exact) == Status::kSuccess);
         assert(ch.submit() == Status::kSuccess);

         // One entry above max_user must be cleanly rejected BEFORE mutating entries,
         // keeping the channel empty and healthy.
         std::vector<ExecItem> plus1(max_user + 1);
         assert(ch.exec(plus1) == Status::kNoSpace);
         assert(ch.num_entries == 0);

         // Fill almost full (leave room for 2043/2044 boundary probe):
         std::vector<ExecItem> near_limit(max_user);
         assert(ch.exec(near_limit) == Status::kSuccess);
         // Asking for 1 more wait or 1 more exec MUST return kNoSpace without corrupting,
         // and subsequent submit MUST succeed (never returning kNoSpace!).
         assert(ch.enqueue_wait(false) == Status::kNoSpace);
         assert(ch.exec(std::vector<ExecItem>(1)) == Status::kNoSpace);
         assert(ch.full_barrier() == Status::kNoSpace);
         assert(ch.submit() == Status::kSuccess);
      }
   }
}

void test_prefix_plus_large_incomplete_split() {
   SimChannel ch;
   ch.mapped_completion_enabled = true;
   // 50 complete entries followed by an incomplete chain of 2000 entries -> 2050 total.
   // Together they exceed 2040, so run_ctx_exec must split at 50, flush, then run the 2000 chain!
   std::vector<ExecItem> execs(2050);
   for (size_t i = 50; i + 1 < execs.size(); ++i) {
      execs[i].incomplete = true;
   }
   execs.back().incomplete = false;

   assert(run_ctx_exec(ch, execs) == Status::kSuccess);
   assert(ch.submit() == Status::kSuccess);
   assert(ch.exec_entries_total == execs.size());
}

void test_randomized_fuzz_sequences() {
   std::mt19937 rng(0xC0A54100u);
   for (bool mapped : {false, true}) {
      for (bool total_order : {false, true}) {
         SimChannel ch;
         ch.mapped_completion_enabled = mapped;
         ch.total_order_channels = total_order;
         ch.global_fence_valid = total_order;
         ch.global_channel_id = 42;

         for (int iter = 0; iter < 15000; ++iter) {
            const uint32_t op = rng() % 10;
            if (op < 3) {
               Status st = ch.enqueue_wait(false);
               if (st == Status::kNoSpace) {
                  assert(ch.submit() == Status::kSuccess);
                  assert(ch.enqueue_wait(false) == Status::kSuccess);
               } else {
                  assert(st == Status::kSuccess);
               }
            } else if (op == 3) {
               Status st = ch.full_barrier();
               if (st == Status::kNoSpace) {
                  assert(ch.submit() == Status::kSuccess);
                  assert(ch.full_barrier() == Status::kSuccess);
               } else {
                  assert(st == Status::kSuccess);
               }
            } else if (op < 9) {
               const uint32_t n = 1 + (rng() % 260);
               std::vector<ExecItem> batch(n);
               uint32_t chain = 0;
               for (uint32_t i = 0; i + 1 < n; ++i) {
                  if (chain < 16 && (rng() % 3 == 0)) {
                     batch[i].incomplete = true;
                     chain++;
                  } else {
                     chain = 0;
                  }
               }
               batch.back().incomplete = false;
               assert(run_ctx_exec(ch, batch) == Status::kSuccess);
            } else {
               assert(ch.submit() == Status::kSuccess);
            }
         }
         assert(ch.submit() == Status::kSuccess);
      }
   }
}

} // namespace

int main() {
   test_old_bug_boundary_now_impossible();
   test_prefix_plus_large_incomplete_split();
   test_randomized_fuzz_sequences();
   std::printf("PASS horizon_gpfifo_reservation_test: all boundary, split, and 60k fuzz ops verified\n");
   return 0;
}
