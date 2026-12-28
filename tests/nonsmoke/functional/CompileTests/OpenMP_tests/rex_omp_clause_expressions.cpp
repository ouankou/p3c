#include <array>
#include <cstdio>
#include <omp.h>
#include <string>
#include <vector>

// The expressions of clauses can be anything that the language allows.

enum class level { one = 1, two = 2 };

struct size {
  int count;
  static constexpr int fixed = 3;
  explicit operator int() const { return count; }
  int get() const { return count; }
};

namespace app {
int threads(int n) { return n; }
double threads(double n) { return n; }
template <class T> int bytes() { return sizeof(T); }
} // namespace app

struct base {
  int width;
};

template <int N> struct grid : base {
  enum { size = N };
  static int count;
  int height;

  template <class F> int sum(F f) const {
    int sum = 0;
#pragma omp parallel for num_threads(size) if (height > this->width)           \
    reduction(+ : sum) collapse(sizeof(char) + 1)
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j)
        sum += f(i, j);
    return sum;
  }

  int declaredLater() {
    int threads = 0;
#pragma omp parallel num_threads(later) reduction(+ : threads)
    threads += 1;
    return threads;
  }
  int later = 3;
};
template <int N> int grid<N>::count = N;

template <class T> struct pool {
  T workers;
  std::vector<int> items;

  int sum(int extra) {
    int sum = 0;
#pragma omp parallel for num_threads(static_cast<int>(workers) + extra)        \
    schedule(static, sizeof(T) / sizeof(int))                                  \
    reduction(+ : sum) if (parallel : items.size() > 1)
    for (int i = 0; i < 10; ++i)
      sum += i;
    return sum;
  }
};

template <class... T> int pack(T... values) {
  int threads = 0;
#pragma omp parallel num_threads(sizeof...(T) + 2) reduction(+ : threads)
  threads += 1;
  return threads;
}

constexpr int operator""_threads(unsigned long long value) { return value; }

// The written source has the same spelling of literals.
static int literals() {
  int sum = 0;
#pragma omp parallel num_threads(0x2_threads - 0b1 + 01)                       \
    if ('a' != L'\x62' && 0x1p3 > 1e0) reduction(+ : sum)
#pragma omp atomic hint(0X4)
  sum += 0X1;
  return sum;
}

int main() {
  size two{2};
  std::vector<int> items(4);
  std::string text = "abc";
  std::array<int, 2> pair{{1, 2}};
  int n = 3, threads = 0;

#pragma omp parallel num_threads(static_cast<int>(level::two))                 \
    reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads((int)two) reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads(size(two).get()) reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads(size::fixed) reduction(+ : threads)
  threads += 1;
  std::printf("classes: %d\n", threads);

#pragma omp parallel num_threads(app::threads(n))                              \
    reduction(+ : threads) if (items.size() > 2 && n)
  threads += 1;
#pragma omp parallel num_threads(app::bytes<int>()) reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads(text.size()) reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads((text + "d").length()) reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads(pair[1]) reduction(+ : threads)
  threads += 1;
#pragma omp parallel num_threads(std::get<1>(pair)) reduction(+ : threads)
  threads += 1;
  std::printf("functions: %d\n", threads);

  auto reference = [&] {
    int count = 0;
#pragma omp parallel num_threads(n) reduction(+ : count)
    count += 1;
    return count;
  };
  auto copy = [=] {
    int count = 0;
    auto inner = [&] {
#pragma omp parallel num_threads(pair[1]) reduction(+ : count)
      count += 1;
    };
    inner();
    return count;
  };
  std::printf("lambdas: %d %d\n", reference(), copy());

  grid<3> values{};
  values.width = 1;
  values.height = 2;
  std::printf("templates: %d %d %d %d\n",
              values.sum([](int a, int b) { return a * b; }),
              values.declaredLater(), pool<int>{2, {1, 2}}.sum(1),
              pack(1, 2.0));
#pragma omp parallel num_threads(grid<2>::count) reduction(+ : threads)
  threads += 1;
  std::printf("static member: %d\n", threads);
  std::printf("%d\n", literals());
  return 0;
}
