// Target regions use constants of the functions around them where only a
// constant is allowed.

#include <cstdio>

template <int N> int get() { return N * 10; }

int variables(int sum) {
  const int n = 3;
  constexpr double factor = 1.5;
  int list[n] = {1, 2, 3};
#pragma omp target map(tofrom : sum) map(to : list)
  {
    int values[n] = {4, 5};
    switch (values[1]) {
    case n + 2:
      sum += 6;
      break;
    case n:
      sum += 7;
    }
    static_assert(n == 3, "");
    constexpr int square = n * n;
    auto shift = [](int value) { return value << n; };
    sum += list[n - 1] + (int)(factor * 2) + get<n>() + square + shift(1);
  }
#pragma omp target teams distribute parallel for reduction(+ : sum)            \
    map(to : list)
  for (int i = 0; i < n; ++i) {
    int values[n + 1] = {i};
    sum += values[0] * n + list[i];
  }
  return sum;
}

int main() { std::printf("%d\n", variables(1)); }
