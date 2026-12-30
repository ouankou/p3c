// Regions in functions and lambdas with parameters of the type `auto`
#include <cstdio>

int abbreviated(auto x, const auto &y) {
  int s = 0;
#pragma omp parallel num_threads(1) reduction(+ : s)
  s += x + y;
  return s;
}

template <typename T> T mixed(T x, auto *p) {
  auto y = *p;
#pragma omp parallel num_threads(1)
  {
    y += x;
    *p += y;
  }
  return *p;
}

int main() {
  auto generic = [](auto x) {
    int s = 0;
#pragma omp parallel num_threads(1) reduction(+ : s)
    s += x;
    return s;
  };
  int number = 5;
  std::printf("%d\n", abbreviated(4, 3L));
  std::printf("%d\n", mixed(4, &number));
  std::printf("%d\n", generic(4));
  return 0;
}
