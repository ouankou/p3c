// The other source file of rex_outliner_separate_names.cpp

#include "rex_outliner_separate_names.h"

static int counter = 20;
static int plus(int n) { return n + 20; }
static constexpr int minus(int n) {
  struct step {
    constexpr int get() const { return 20; }
  };
  auto less = [](int k) { return k - step().get(); };
  return less(n);
}
static constexpr int unused(int n = 1) { return n * 20; }
namespace space {
static const int list[2] = {20, 21};
static int next(int n) {
  static int calls = 20;
  return n + ++calls;
}
} // namespace space

operation third;

bool other_names_are_right() {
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
    third = &unused;
    e = twice(2);
    i = series<int>::next();
    j = third(2) + unused();
  }
  return a == 43 && counter == 22 && counted<&counter>::next() == 23 &&
         b == 21 && calling<plus>::call(2) == 22 && c == -19 &&
         calling<minus>::call(2) == -18 && d == 45 && space::next(0) == 23 &&
         p == space::list && p == first_of<space::list>() && *p == 20 &&
         f == plus && g == minus && f(3) == 23 && g(3) == -17 && e == 4 &&
         i == 6 && series<int>::next() == 7 && j == 60;
}
