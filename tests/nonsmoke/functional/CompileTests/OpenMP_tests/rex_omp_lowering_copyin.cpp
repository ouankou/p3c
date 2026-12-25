#include <cstdio>
struct Limits {
  int low = 1, high = 2;
  Limits &operator=(const Limits &other) {
    low = other.low;
    high = other.high + 100;
    return *this;
  }
};
namespace settings {
Limits limits;
int depth;
#pragma omp threadprivate(limits, depth)
} // namespace settings
int main() {
  int low = 0, high = 0, depth = 0;
  settings::limits.low = 5;
  settings::limits.high = 6;
  settings::depth = 9;
#pragma omp parallel copyin(settings::limits, settings::depth) num_threads(3) reduction(+ : low, high, depth)
  {
    low += settings::limits.low;
    high += settings::limits.high;
    depth += settings::depth;
  }
  std::printf("%d %d %d\n", low, high, depth);
}
