#include "../overlay/mindover-recomp/native/frame_prune.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <random>

using namespace native;
// Four pixels per surface, two target pairs and two resolved textures per aspect.
// Live draws blend using the old colour, resolved texture and depth/stencil.
struct State {
  int surfaces[5][4][3]{};
  int textures[2][2][4]{};
  bool operator==(const State&) const = default;
};
static State Run(const Frame& f) {
  State s;
  for (Command cmd : f.commands) {
    for (int x = 0; x < 4; ++x) {
      if (cmd.type == Command::Type::kResolve) {
        const auto& r = f.resolves[cmd.index];
        if (x >= r.x0 && x < r.x1)
          s.textures[r.depth][r.dest.fetch[1]-1][x] = s.surfaces[r.source][x][r.depth];
      } else if (cmd.type == Command::Type::kClear) {
        const auto& c = f.clears[cmd.index];
        if (!c.rects.empty() && x >= 2) continue;
        if (c.colour) s.surfaces[c.targets.colour][x][0] = int(c.colour_value[0]);
        if (c.depth) s.surfaces[c.targets.depth][x][1] = int(c.depth_value);
        if (c.stencil) s.surfaces[c.targets.depth][x][2] = c.stencil_value;
      } else {
        const auto& d = f.draws[cmd.index];
        int& colour = s.surfaces[d.targets.colour][x][0];
        int* ds = s.surfaces[d.targets.depth][x];
        const int v = (cmd.index + colour + ds[1] + ds[2] +
                       s.textures[0][0][x] + s.textures[1][1][x]) % 31;
        if (d.colour_mask) colour = v;
        if (d.depth_test && d.depth_write) ds[1] = v;
        if (d.stencil.enable) ds[2] = v;
      }
    }
  }
  return s;
}
int main() {
  std::mt19937 rng(28);
  unsigned draws=0, clears=0, resolves=0;
  std::vector<uint8_t> flags;
  for (unsigned n=0; n<3000; ++n) {
    Frame f{};
    for (int i=0; i<64; ++i) {
      const Targets t{1u+uint32_t(rng()%2),3u+uint32_t(rng()%2)};
      switch (rng()%3) {
        case 0: {
          DrawCommand d{}; d.targets=t; d.colour_mask=rng()%2;
          d.depth_test=true; d.depth_write=rng()%2; d.stencil.enable=rng()%2;
          f.commands.push_back({Command::Type::kDraw,uint32_t(f.draws.size())});
          f.draws.push_back(d); break;
        }
        case 1: {
          ClearCommand c{}; c.targets=t; c.colour=rng()%2; c.depth=rng()%2; c.stencil=rng()%2;
          c.colour_value[0]=rng()%13; c.depth_value=rng()%11; c.stencil_value=rng()%7;
          if (rng()%2) c.rects.push_back({0,0,2,1});
          f.commands.push_back({Command::Type::kClear,uint32_t(f.clears.size())});
          f.clears.push_back(c); break;
        }
        default: {
          ResolveCommand r{}; r.depth=rng()%2; r.source=r.depth?t.depth:t.colour;
          r.dest.fetch[1]=1+rng()%2; r.x1=rng()%2?2:4;
          f.commands.push_back({Command::Type::kResolve,uint32_t(f.resolves.size())});
          f.resolves.push_back(r);
        }
      }
    }
    const State before=Run(f);
    const auto k=PruneFrame(f,flags);
    assert(before==Run(f));
    draws+=k.draws; clears+=k.clears; resolves+=k.resolves;
  }
  assert(draws && clears && resolves);
  std::printf("3000 frames, draws=%u clears=%u resolves=%u\n",draws,clears,resolves);
}
