#include "../overlay/mindover-recomp/native/write_watch_epoch.h"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>

namespace {
using namespace native::write_watch_epoch;

bool LegacyAnyNewer(uint32_t first, uint32_t last, uint64_t ticket,
                    const std::atomic<uint64_t>* pages) {
  for (uint32_t page = first; page <= last; ++page) {
    if (pages[page].load(std::memory_order_acquire) > ticket) return true;
  }
  return false;
}

void Zero(std::atomic<uint64_t>* values, uint32_t count) {
  for (uint32_t i = 0; i < count; ++i) values[i].store(0, std::memory_order_relaxed);
}

bool BlockIndexedAnyNewer(uint32_t first, uint32_t last, uint64_t ticket,
                          const std::atomic<uint64_t>* pages,
                          const std::atomic<uint64_t>* blocks) {
  if (first > last || last >= kPageCount) return true;
  return AnyNewerBlocks(first, last, ticket, pages, blocks);
}
}  // namespace

int main() {
  auto pages = std::make_unique<std::atomic<uint64_t>[]>(kPageCount);
  auto blocks = std::make_unique<std::atomic<uint64_t>[]>(kBlockCount);
  auto groups = std::make_unique<std::atomic<uint64_t>[]>(kGroupCount);
  Zero(pages.get(), kPageCount);
  Zero(blocks.get(), kBlockCount);
  Zero(groups.get(), kGroupCount);

  assert(!AnyNewer(0, 0, 1, pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(15, 16, 1, pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(16, 31, 1, pages.get(), blocks.get(), groups.get()));
  assert(AnyNewer(2, 1, 0, pages.get(), blocks.get(), groups.get()));
  assert(AnyNewer(kPageCount, kPageCount, 0, pages.get(), blocks.get(), groups.get()));
  assert(AnyNewer(0, kPageCount, 0, pages.get(), blocks.get(), groups.get()));

  // A dirty 64 KiB block must still produce the exact old page-level answer.
  MarkWritten(19, 19, 4, pages.get(), blocks.get(), groups.get());
  assert(AnyNewer(19, 19, 3, pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(18, 18, 3, pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(32, 32, 3, pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(19, 19, 4, pages.get(), blocks.get(), groups.get()));

  // A changed 1 MiB group still resolves to the exact 4 KiB page answer.
  constexpr uint32_t kPagesPerGroup = kPagesPerBlock * kBlocksPerGroup;
  MarkWritten(kPagesPerGroup + 37, kPagesPerGroup + 37, 5,
              pages.get(), blocks.get(), groups.get());
  assert(AnyNewer(kPagesPerGroup + 37, kPagesPerGroup + 37, 4,
                  pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(kPagesPerGroup + 38, kPagesPerGroup + 38, 4,
                   pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(kPagesPerGroup - 1, kPagesPerGroup - 1, 4,
                   pages.get(), blocks.get(), groups.get()));
  // A query crossing a summary boundary is still precise down to 4 KiB.
  MarkWritten(kPagesPerGroup - 1, kPagesPerGroup - 1, 6,
              pages.get(), blocks.get(), groups.get());
  assert(AnyNewer(kPagesPerGroup - 2, kPagesPerGroup + 2, 5,
                  pages.get(), blocks.get(), groups.get()));
  assert(!AnyNewer(kPagesPerGroup - 2, kPagesPerGroup - 2, 5,
                   pages.get(), blocks.get(), groups.get()));
  groups[0].store(1, std::memory_order_release);  // update-in-progress fails closed
  assert(AnyNewer(0, kPagesPerGroup - 1, 0, pages.get(), blocks.get(), groups.get()));
  groups[0].store(0, std::memory_order_release);

  // Differential check with deterministic random writes, ranges and tickets.
  std::mt19937_64 rng(0x4D494E444F564552ull);
  uint64_t epoch = 10;
  for (uint32_t i = 0; i < 20000; ++i) {
    if ((rng() & 3u) == 0) {
      const uint32_t first = uint32_t(rng() % kPageCount);
      const uint32_t count = 1 + uint32_t(rng() % 256);
      const uint32_t last = std::min(first + count - 1, kPageCount - 1);
      MarkWritten(first, last, ++epoch, pages.get(), blocks.get(), groups.get());
    }
    const uint32_t first = uint32_t(rng() % kPageCount);
    const uint32_t count = 1 + uint32_t(rng() % 1024);
    const uint32_t last = std::min(first + count - 1, kPageCount - 1);
    const uint64_t ticket = epoch > 500 ? epoch - (rng() % 500) : 0;
    assert(AnyNewer(first, last, ticket, pages.get(), blocks.get(), groups.get()) ==
           LegacyAnyNewer(first, last, ticket, pages.get()));
  }

  // Host microbenchmark of the common unchanged-texture path. This is not a
  // Switch performance claim; it compares identical queries and semantics.
  constexpr uint32_t kQueries = 20000;
  constexpr uint32_t kPagesPerTexture = 512;  // 2 MiB base+mip extent.
  std::mt19937 rng32(0x29u);
  std::unique_ptr<uint32_t[]> starts(new uint32_t[kQueries]);
  for (uint32_t i = 0; i < kQueries; ++i) {
    starts[i] = uint32_t(rng32() % (kPageCount - kPagesPerTexture));
  }
  uint64_t sink = 0;
  const auto before = std::chrono::steady_clock::now();
  for (uint32_t i = 0; i < kQueries; ++i) {
    sink += LegacyAnyNewer(starts[i], starts[i] + kPagesPerTexture - 1, epoch,
                           pages.get());
  }
  const auto legacy_end = std::chrono::steady_clock::now();
  for (uint32_t i = 0; i < kQueries; ++i) {
    sink += BlockIndexedAnyNewer(starts[i], starts[i] + kPagesPerTexture - 1, epoch,
                                 pages.get(), blocks.get());
  }
  const auto block_end = std::chrono::steady_clock::now();
  for (uint32_t i = 0; i < kQueries; ++i) {
    sink += AnyNewer(starts[i], starts[i] + kPagesPerTexture - 1, epoch,
                     pages.get(), blocks.get(), groups.get());
  }
  const auto indexed_end = std::chrono::steady_clock::now();
  const auto legacy_us = std::chrono::duration_cast<std::chrono::microseconds>(
      legacy_end - before).count();
  const auto indexed_us = std::chrono::duration_cast<std::chrono::microseconds>(
      block_end - legacy_end).count();
  const auto grouped_us = std::chrono::duration_cast<std::chrono::microseconds>(
      indexed_end - block_end).count();
  std::cout << "Differential: 20,000 randomized ranges passed\n"
            << "Host benchmark, 20,000 unchanged 2 MiB ranges: page scan=" << legacy_us
            << " us, 64 KiB summaries=" << indexed_us << " us, 1 MiB summaries=" << grouped_us
            << " us, sink=" << sink << "\n";
  assert(sink == 0);
}
