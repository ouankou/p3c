// Clauses that use function templates and containers of the standard library
#include <algorithm>
#include <cstdio>
#include <vector>

template <typename Container> static int sizes(const Container &items) {
  int sum = 0;
#pragma omp parallel num_threads(items.size()) if (!items.empty())             \
    reduction(+ : sum)
  sum += items[0];
#pragma omp parallel num_threads(items.at(1)) reduction(+ : sum)
  sum += 10;
  return sum;
}

template <typename T> static int elements(T count) {
  std::vector<T> list(3, count);
  int sum = 0;
#pragma omp parallel num_threads(list[1]) if (list.size() == 3)                \
    reduction(+ : sum)
  sum += 1;
#pragma omp parallel for num_threads(list.front())                             \
    schedule(static, list.back()) reduction(+ : sum)
  for (int i = 0; i < 9; ++i)
    sum += 10 * i;
  return sum;
}

static int chosen(int n, double x) {
  int sum = 0;
#pragma omp parallel num_threads(std::max(n / 3, 1)) if (std::min(x, 9.0) > 4) \
    reduction(+ : sum)
  sum += 1;
#pragma omp parallel for schedule(static, std::max(n / 2, 1)) num_threads(2)   \
    reduction(+ : sum)
  for (int i = 0; i < 20; ++i)
    sum += 10 * i;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp taskloop grainsize(std::max(n, 2)) reduction(+ : sum)              \
    priority(std::min(n, 3))
  for (int i = 0; i < 20; ++i)
    sum += 10000 * i;
  return sum;
}

int main() {
  std::printf("%d %d\n", chosen(6, 4.5), chosen(9, 2.5));
  std::printf("%d\n", sizes(std::vector<int>{4, 2, 1}));
  std::printf("%d %d\n", elements(2), elements(4L));
}
