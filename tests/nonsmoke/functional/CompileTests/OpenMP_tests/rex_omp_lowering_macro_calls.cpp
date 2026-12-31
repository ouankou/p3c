// Clauses in templates and classes use macros with parameters.
#include <cstdio>

#define AT_LEAST(a, b) ((a) > (b) ? (a) : (b))
#define SIZE_OF(type) static_cast<int>(sizeof(type))
#define SUM_INTO(variable) reduction(+ : variable)

template <int N, typename T> struct Box {
  T items[N];
  static constexpr int threads = N / 2;
};

template <int N, typename T> T sum(const Box<N, T> &box) {
  T total = 0;
#pragma omp parallel for num_threads(AT_LEAST(N, 2)) SUM_INTO(total)
  for (int i = 0; i < N; ++i)
    total += box.items[i];
  return total;
}

int main() {
  using Doubles = Box<8, double>;
  Doubles box;
#pragma omp parallel for schedule(dynamic, AT_LEAST(SIZE_OF(char), 2))
  for (int i = 0; i < 8; ++i)
    box.items[i] = i + 0.5;

  int threads = 0;
#pragma omp parallel num_threads(AT_LEAST(Doubles::threads, 1)) SUM_INTO(threads)
  threads += 1;

  std::printf("%.1f %d\n", sum(box), threads);
}
