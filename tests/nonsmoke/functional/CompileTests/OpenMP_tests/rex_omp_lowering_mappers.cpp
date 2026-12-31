// Mappers of kernels in the statements of functions
#include <cstdio>
struct V {
  int n;
  int *p;
};
#pragma omp declare mapper(V v) map(to : v.n, v.p) map(v.p[0 : v.n])
namespace names {
struct W {
  int n;
  int *p;
};
#pragma omp declare mapper(W w) map(to : w.n, w.p) map(w.p[0 : w.n])
struct User {
  W w;
  void run(int k) {
    W x = w;
    try {
      switch (k) {
      case 1:
        for (int i = 0; i < 2; ++i)
          if (i == 0) {
#pragma omp target map(x)
            x.p[0] += 1;
          } else if (i == 1) {
#pragma omp target map(x)
            x.p[1] += 1;
          }
        break;
      default:
        do {
#pragma omp target map(x)
          x.p[2] += 5;
        } while (++k < 0);
      }
      throw 1;
    } catch (int) {
#pragma omp target map(x)
      x.p[3] += 7;
    }
  }
};
} // namespace names
static void f(V v, int t) {
  while (t < 2) {
    ++t;
#pragma omp target map(v) map(to : t)
    v.p[t] += 100;
  }
}
int main() {
  int a[4] = {0}, b[4] = {0};
  names::User u = {{4, a}};
  u.run(1);
  u.run(2);
  f(V{4, b}, 0);
  std::printf("%d %d %d %d, %d %d %d %d\n", a[0], a[1], a[2], a[3], b[0], b[1],
              b[2], b[3]);
}
