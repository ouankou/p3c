// Lambdas in regions without braces. The outlined functions are outside of the
// namespace, where the names in the lambdas mean other functions.

#include <cstdio>

namespace inner {
template <typename Number> Number shift(Number number) { return number + 1; }

int direct(int number) {
  int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  result += [](int value) { return shift(value); }(number);
  return result;
}

int nested(int number) {
  int result = 0;
#pragma omp parallel for num_threads(2) reduction(+ : result)
  for (int index = 0; index < 4; ++index)
    result += [&] {
      return [](int value) { return 2 * shift(value); }(number + index);
    }();
  return result;
}

int inTask(int number) {
  int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(result)
  result = [number] { return shift(number); }();
  return result;
}
} // namespace inner

template <typename Number> Number shift(Number number) { return -number; }

int main() {
  std::printf("direct %d\n", inner::direct(3));
  std::printf("nested %d\n", inner::nested(3));
  std::printf("task %d\n", inner::inTask(3));
  std::printf("outside %d\n", shift(3));
  return 0;
}
