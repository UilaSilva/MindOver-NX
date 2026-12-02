#include "../include/v28_xenos_policy.h"
#include <cassert>
using namespace mindover::v28;
int main() {
  for (unsigned flags=0; flags<32; ++flags) {
    const bool empty=flags&1, keep=flags&2, never=flags&4, colour=flags&8, depth=flags&16;
    const bool can_change_stencil=!empty && !keep;
    const bool can_write_fragment=!empty && !never && (colour || depth);
    assert(NoRasterWrites(empty, keep, never, colour, depth)==!(can_change_stencil || can_write_fragment));
  }
  const int owners[2]{};
  const ClearWitness a{owners,1,2,3,4,5,6,7,false};
  assert(a==a); assert(CanReuseClear(a,a));
  auto b=a; b.owner=owners+1; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; ++b.epoch; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; ++b.submission; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; ++b.edram; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; ++b.coords; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; ++b.height; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; ++b.lo; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; ++b.hi; assert(a!=b); assert(!CanReuseClear(a,b));
  b=a; b.depth=true; assert(a!=b); assert(!CanReuseClear(a,b));
}
