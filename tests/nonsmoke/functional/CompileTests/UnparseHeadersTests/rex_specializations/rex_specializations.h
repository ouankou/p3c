#pragma once
#include "rex_changed.h"

namespace rex {
template <typename T, bool IsLarge, int Count = 2> struct pick {
  static int get() { return 1; }
};
template <typename T> struct pick<T, true> {
  static int get() { return sizeof(T); }
};
template <typename T> struct pick<T, false, 2 + 3> {
  static int get() { return 30; }
};
template <int Number> constexpr int twice = 2 * Number;
template <> constexpr int twice<'a'> = 7;
} // namespace rex
