#include <cstdio>

// Directives for templates, members and functions of namespaces
#pragma omp declare simd uniform(scale) linear(index : 1) notinbranch
template <typename T> T weight(T value, T scale, int index) {
  return value * scale + index;
}

struct line {
  double slope, start;
#pragma omp declare simd uniform(this) simdlen(4)
  double at(double x) const { return slope * x + start; }
#pragma omp declare simd linear(ref(x))
  static double twice(const double &x) { return 2 * x; }

private:
  static int hidden(int i) { return i; }

public:
#pragma omp declare simd
  static int shown(int i) { return hidden(i); }
};

namespace space {
#pragma omp declare simd aligned(p : 16) uniform(p)
#pragma omp declare simd
int item(const int *p, int i) { return p[i]; }
} // namespace space

int main() {
  double values[64], sum = 0;
  int items[64];
  line l = {3, 4};
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < 64; i++) {
    items[i] = line::shown(i);
    values[i] = weight(1.0 * i, 2.0, i) + l.at(i) + space::item(items, i);
    sum += values[i] + line::twice(values[i]);
  }
  std::printf("%g %g\n", values[63], sum);
  return 0;
}
