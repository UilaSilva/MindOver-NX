#pragma once
#include <cstdint>

template<class Buffer, class Type>
struct IndexBindingState {
  Buffer buffer{};
  uint64_t offset{};
  Type type{};
  bool valid = false;

  bool Change(Buffer next_buffer, uint64_t next_offset, Type next_type) {
    if (valid && buffer == next_buffer && offset == next_offset && type == next_type) return false;
    buffer = next_buffer;
    offset = next_offset;
    type = next_type;
    valid = true;
    return true;
  }
};
