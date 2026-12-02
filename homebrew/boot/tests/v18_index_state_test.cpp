#include "v18_index_state.h"
#include <array>
#include <cassert>
#include <tuple>

// Every draw must see exactly the binding selected by its original command.
int main() {
  using Key = std::tuple<int, uint64_t, int>;
  const std::array<Key, 5> keys{{{0,0,0},{1,0,0},{1,4,0},{1,4,1},{1,1ull<<33,1}}};
  for (auto first : keys) for (auto second : keys) for (auto third : keys) {
    IndexBindingState<int,int> cache;
    Key applied{};
    unsigned emitted = 0;
    for (auto key : {first,second,third}) {
      auto [buffer, offset, type] = key;
      if (cache.Change(buffer,offset,type)) {
        applied = key;
        ++emitted;
      }
      assert(applied == key);
    }
    assert(emitted == 1u + (first != second) + (second != third));
  }
}
