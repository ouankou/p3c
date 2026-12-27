// Reductions of arrays in templates, member functions and through references
#include <cstdio>
#include <vector>

template <typename T, int N> T sum(T (&a)[N], T *p, int n) {
#pragma omp parallel for num_threads(2) reduction(+ : a, p[1 : n])
  for (int i = 0; i < 12; i++)
    a[i % N] += i, p[1 + i % n] += T(1);
  return a[0] + p[1];
}

struct box {
  double v[4] = {1, 2, 3, 4};
  double run(int n) {
    double *q = v;
#pragma omp parallel for num_threads(2) reduction(max : q[0 : n])
    for (int i = 0; i < 10; i++)
      q[i % n] = q[i % n] > i ? q[i % n] : i;
    return q[0] + q[1];
  }
};

int main() {
  int a[3] = {}, b[4] = {};
  std::printf("%d", sum(a, b, 2));
  std::printf(" %d %d\n", a[2], b[2]);
  double c[2] = {}, d[3] = {};
  std::printf("%g", sum(c, d, 2));
  std::printf(" %g\n", d[2]);
  box x;
  std::printf("%g", x.run(3));
  std::printf(" %g\n", x.v[2]);
  std::vector<int> w(5, 1);
  int *p = w.data();
  int *&r = p;
#pragma omp parallel for num_threads(3) reduction(+ : r[0 : 5])
  for (int i = 0; i < 20; i++)
    r[i % 5] += i;
  for (int value : w)
    std::printf("%d ", value);
  std::puts("");
}
