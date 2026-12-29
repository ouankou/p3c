// Variables, types and casts with prototypes that are written in a region
#include <cstdio>

struct item {
  int value = 2;
  int times(int factor) const { return factor * value; }
  static int three(int factor) { return factor * 3; }
};

template <typename T> static T twice(T value) { return 2 * value; }

template <typename T> static T in_template(T value) {
  T sum = T(0);
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
    T (*pointer)(T) = twice<T>;
    T (*table[])(T value) = {twice<T>, pointer};
    sum += pointer(value) + table[1](value);
  }
  return sum;
}

int main() {
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
    int (*pointer)(int) = twice<int>;
    int (&reference)(int) = twice<int>;
    int (item::*member)(int factor) const = &item::times;
    auto deduced = &item::three;
    using function = int(int value);
    function *alias = pointer;
    auto lambda = [](int (*inner)(int), int value) -> int {
      int (*again)(int) = inner;
      return again(value);
    };
    item one;
    sum += pointer(1) + reference(2) + (one.*member)(3) + deduced(4);
    sum += alias(5) + lambda(alias, 6);
    sum += reinterpret_cast<int (*)(int number)>(alias)(7);
  }
  std::printf("%d %d %g\n", sum, in_template(3), in_template(0.5));
  return 0;
}
