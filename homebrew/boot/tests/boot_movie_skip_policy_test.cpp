#include <cstdint>

#include "boot_movie_skip_policy.h"

using namespace mindover::boot;
static_assert(ShouldCompleteBootMovieSequence(true));
static_assert(!ShouldCompleteBootMovieSequence(false));
static_assert(SelectPostBootExit(kExitPlayMovie, true) == kExitLeaveMovieState);
static_assert(SelectPostBootExit(kExitRadicalSkip, true) == kExitLeaveMovieState);
static_assert(SelectPostBootExit(kExitPlayMovie, false) == kExitPlayMovie);
static_assert(SelectPostBootExit(54, true) == 54);  // title loading is not bypassed
static_assert(SelectPostBootExit(87, true) == 87);  // menu/save flow is not bypassed

int main() { return 0; }
