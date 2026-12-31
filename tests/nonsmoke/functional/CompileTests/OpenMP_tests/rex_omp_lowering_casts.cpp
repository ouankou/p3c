// Clauses can have casts in every notation, and the operators that ask for the
// size, the alignment or the exceptions of something.
#include <cstddef>
#include <cstdio>

using small = short;
enum color { red, green, blue };
namespace types {
using number = unsigned;
}

static int next(long value) { return static_cast<int>(value) + 1; }
static int next(double) { return 100; }

template <typename T> static int count(T value, double limit) {
  int threads = 0, sum = 0;
#pragma omp parallel num_threads((int)value) reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads(int(value) + 1) if (T(limit) > 1)             \
    reduction(+ : threads)
  threads += 10;
#pragma omp parallel for schedule(static, static_cast<int>(value))             \
    firstprivate(limit) reduction(+ : sum)
  for (int i = 0; i < 10; ++i)
    sum += i > limit;
  return threads * 100 + sum;
}

static int clauses(int n, double x) {
  int result = 0;
#pragma omp parallel num_threads(int(x)) reduction(+ : result)
  result += 1;
#pragma omp parallel num_threads(int{3}) reduction(+ : result)
  result += 10;
#pragma omp parallel num_threads(std::size_t{2}) if (std::size_t(n) > 1)       \
    reduction(+ : result)
  result += 100;
#pragma omp parallel num_threads(next(long(n))) if (color(n) == blue)          \
    reduction(+ : result)
  result += 1000;
#pragma omp parallel num_threads(small(n) + types::number(1))                  \
    reduction(+ : result)
  result += 10000;
#pragma omp parallel num_threads(4) if (long(x) == 2 && !bool(n - 2))          \
    reduction(+ : result)
  result += 100000;
  return result;
}

static int operators(int n) {
  int result = 0;
#pragma omp parallel num_threads(sizeof(char[3])) if (noexcept(n))             \
    reduction(+ : result)
  result += 1;
#pragma omp parallel num_threads(alignof(short)) if (noexcept(next(1L)))       \
    reduction(+ : result)
  result += 10;
#pragma omp parallel num_threads(                                              \
        int(sizeof(char[2][blue]))) if (__alignof__(char) == 1)                \
    reduction(+ : result)
  result += 100;
#pragma omp parallel num_threads(2) if (n * 1.0L > 1.5l) reduction(+ : result)
  result += 1000;
  return result;
}

int main() {
  std::printf("%d %d %d\n", count(3, 2.5), count(2L, 0.5), count(2.5, 4.0));
  std::printf("%d %d\n", clauses(2, 2.75), clauses(1, 3.5));
  std::printf("%d %d\n", operators(1), operators(2));
}
