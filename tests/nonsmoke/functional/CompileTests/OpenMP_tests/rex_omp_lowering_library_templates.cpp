// Clauses that use the containers of the standard library in templates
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

int main() {
  std::printf("%d\n", sizes(std::vector<int>{4, 2, 1}));
  std::printf("%d %d\n", elements(2), elements(4L));
}
