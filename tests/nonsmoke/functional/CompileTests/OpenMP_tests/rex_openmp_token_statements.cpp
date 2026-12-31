// A directive takes the statement behind it out of the text of its block.
#include <cstdio>

template <typename T> T sum(const T *values, int count) {
  T result = 0;
#pragma omp parallel for reduction(+ : result)
  for (int i = 0; i < count; ++i)
    result += values[i];
  return result;
}

struct Box {
  int value = 0;
  void add(int count) {
#pragma omp parallel for
    for (int i = 0; i < count; ++i)
#pragma omp atomic
      value += i;
  }
};

namespace inner {
int count;
void step() {
#pragma omp critical
  ++count;
}
} // namespace inner

int main() {
  const double values[3] = {1, 2, 3};
  Box box;
  box.add(5);
  inner::step();
  auto increment = [&] {
#pragma omp critical
    box.value += 1;
  };
  increment();
  try {
#pragma omp critical
    box.value += 2;
  } catch (...) {
#pragma omp critical
    box.value += 3;
  }
  std::printf("%g %d %d\n", sum(values, 3), box.value, inner::count);
}
