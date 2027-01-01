// Two source files of a program can have static objects of the same names. A
// separate file shares the objects of its own source file. The other file has
// other values.

#include "rex_outliner_separate_names.h"

static int counter = 10;
static int plus(int n) { return n + 10; }
// The lambda and the local class have names that contain the function's.
static constexpr int minus(int n) {
  struct step {
    constexpr int get() const { return 10; }
  };
  auto less = [](int k) { return k - step().get(); };
  return less(n);
}
static constexpr int unused(int n = 1) { return n * 10; }
namespace space {
static const int list[2] = {10, 11};
static int next(int n) {
  static int calls = 10;
  return n + ++calls;
}
} // namespace space

operation second;

static bool is_right() {
  int a = 0, b = 0, c = 0, d = 0, e = 0, i = 0, j = 0;
  const int *p = nullptr;
  operation f = nullptr, g = nullptr;
#pragma rose_outline
  {
    a = ++counter + counted<&counter>::next();
    b = calling<plus>::call(1);
    c = calling<minus>::call(1);
    d = space::next(1) + calling<space::next>::call(1);
    p = first_of<space::list>();
    f = plus;
    g = minus;
    second = &unused;
    e = twice(2);
    i = series<int>::next();
    j = second(2) + unused();
  }
  return a == 23 && counter == 12 && counted<&counter>::next() == 13 &&
         b == 11 && calling<plus>::call(2) == 12 && c == -9 &&
         calling<minus>::call(2) == -8 && d == 25 && space::next(0) == 13 &&
         p == space::list && p == first_of<space::list>() && *p == 10 &&
         f == plus && g == minus && f(3) == 13 && g(3) == -7 && e == 4 &&
         i == 6 && series<int>::next() == 7 && j == 30;
}

int main() { return is_right() && other_names_are_right() ? 0 : 1; }
