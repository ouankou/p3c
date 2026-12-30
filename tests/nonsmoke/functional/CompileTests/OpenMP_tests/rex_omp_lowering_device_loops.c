// Loops in kernels: iteration spaces, separate directives for a kernel and its
// loop, collapsed loops, inner loops, and lastprivate variables.
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#define N 9
#define M 7

static long digest(const int *values, int count) {
  long result = 0;
  for (int i = 0; i < count; i++)
    result = (result * 31 + values[i]) % 1000003;
  return result;
}

void iteration_spaces(void) {
  int a[60] = {0}, n = 60, none = 0;
  unsigned u;
  long l;
  short first = 3;
#pragma omp target teams distribute parallel for
  for (int i = n - 1; i >= 0; i -= 7)
    a[i] += 1;
#pragma omp target teams distribute parallel for
  for (u = 4u; u < 50u; u += 3u)
    a[u] += 10;
#pragma omp target teams distribute parallel for
  for (l = first; l != 40; l++)
    a[l] += 100;
#pragma omp target teams distribute parallel for
  for (int i = 0; i <= n - 2; i = i + 2)
    a[i + 1] += 1000;
#pragma omp target parallel for num_threads(3)
  for (int i = 5; 50 > i; ++i)
    a[i] += 10000;
#pragma omp target teams distribute parallel for map(tofrom : a)
  for (int i = 0; i < none; i++)
    a[i] = 0;
  printf("spaces %ld\n", digest(a, n));
}

// There are more threads than iterations. The next index of a thread can be
// outside of the range of its type.
void index_ranges(void) {
  int a[60] = {0}, n = 59, most = INT_MAX;
  unsigned none = 0, last = 0;
  unsigned long long largest = ULLONG_MAX;
#pragma omp target teams distribute parallel for
  for (unsigned i = 57; i > 0; i -= 3)
    a[i] += 1;
#pragma omp target teams distribute parallel for
  for (size_t i = n; i > 0; i--)
    a[i] += 10;
#pragma omp target teams distribute parallel for
  for (unsigned char i = 200; i < 250; i += 5)
    a[i - 200] += 100;
#pragma omp target teams distribute parallel for
  for (int i = most - 40; i < most; i += 4)
    a[i - (INT_MAX - 40)] += 1000;
#pragma omp target teams distribute parallel for
  for (int i = INT_MIN + 30; i > INT_MIN; i -= 7)
    a[i - INT_MIN] += 10000;
#pragma omp target teams distribute parallel for
  for (unsigned long long i = largest - 20; i < largest; i += 3)
    a[i - (largest - 20)] += 100000;
#pragma omp target teams distribute parallel for map(tofrom : a)
  for (unsigned i = none; i > 5; i--)
    a[i % 60] = 0;
#pragma omp target parallel num_threads(50) map(tofrom : a)
  {
    unsigned first = 58;
#pragma omp for
    for (unsigned i = first; i > 1; i -= 2)
      a[i] += 1000000;
  }
#pragma omp target teams distribute parallel for lastprivate(last)             \
    map(tofrom : last)
  for (unsigned i = 30; i > 0; i -= 3)
    last = i;
  printf("ranges %ld %u\n", digest(a, 60), last);
}

void separate_directives(void) {
  int n = 30, a[30];
  for (int i = 0; i < n; i++)
    a[i] = i;
#pragma omp target
#pragma omp teams distribute parallel for
  for (int i = 0; i < n; i++)
    a[i] *= 2;
#pragma omp target map(tofrom : a)
#pragma omp parallel for
  for (int i = 0; i < n; i++)
    a[i] += 1;
#pragma omp target teams map(tofrom : a)
#pragma omp distribute parallel for
  for (int i = 0; i < n; i++)
    a[i] *= 2;
#pragma omp target teams distribute map(tofrom : a)
  for (int i = 0; i < n; i++)
    a[i] += 3;
  printf("separate %ld\n", digest(a, n));
}

void collapsed_loops(void) {
  int a[N][M], b[N][M], n = N, m = M;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++) {
      a[i][j] = i * 10 + j;
      b[i][j] = 0;
    }
#pragma omp target teams distribute parallel for collapse(2) map(to : a)       \
    map(from : b)
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      b[i][j] = a[i][j] * 2;
#pragma omp target teams distribute parallel for collapse(2)
  for (int i = 1; i < n; i += 2)
    for (int j = m - 1; j >= 0; j--)
      b[i][j] += a[i - 1][j];
  printf("collapsed %ld\n", digest(b[0], N * M));
}

void inner_loops(void) {
  int a[N][N], x[N], y[N], z[N], n = N;
  for (int i = 0; i < N; i++) {
    x[i] = i + 1;
    for (int j = 0; j < N; j++)
      a[i][j] = i - j;
  }
#pragma omp target teams distribute parallel for map(to : a, x) map(from : y, z)
  for (int i = 0; i < n; i++) {
    int sum = 0, squares = 0;
    for (int j = 0; j < n; j++)
      sum += a[i][j] * x[j];
#pragma omp simd reduction(+ : squares)
    for (int j = 0; j < n; j++)
      squares += i * j;
    y[i] = sum;
    z[i] = squares;
  }
  printf("inner %ld %ld\n", digest(y, N), digest(z, N));
  int last = 0, own = 7;
#pragma omp target map(tofrom : last, own, y)
  {
#pragma omp simd private(own) lastprivate(last)
    for (int j = 0; j < n; j++) {
      own = 2 * j;
      last = own + 1;
      y[j] = own;
    }
#pragma omp simd collapse(2) private(own)
    for (int i = 0; i < 2; i++)
      for (int j = 0; j < 3; j++) {
        own = 3 * i + j;
        y[own] += own;
      }
  }
  printf("simd %d %d %ld\n", last, own, digest(y, N));
  int product = 5, least = 9;
#pragma omp target map(tofrom : product, least)
  {
#pragma omp simd reduction(* : product)
    for (int j = 0; j < 1; j++)
      product += 2;
#pragma omp simd reduction(min : least)
    for (int j = 7; j < n; j++)
      least = j < least ? j : least;
  }
  printf("simd reductions %d %d\n", product, least);
}

struct pair {
  int first;
  double second;
};

void last_values(void) {
  int n = 60, none = 0, x = -1, y = -1, z = 5, w = 0;
  double d = 0;
#pragma omp target parallel for lastprivate(x, d) num_threads(7)               \
    map(tofrom : x, d)
  for (int i = 0; i < n; i++) {
    x = i * 3;
    d = i * 0.5;
  }
#pragma omp target teams distribute parallel for collapse(2) lastprivate(y)    \
    map(tofrom : y)
  for (int i = 0; i < 7; i++)
    for (int j = 10; j > 0; j -= 3)
      y = i * 100 + j;
#pragma omp target teams distribute parallel for lastprivate(z) map(tofrom : z)
  for (int i = 0; i < none; i++)
    z = i;
#pragma omp target map(tofrom : w)
#pragma omp parallel for firstprivate(w) lastprivate(w)
  for (int i = 0; i < 50; i++)
    w += i;
  printf("last %d %g %d %d %d\n", x, d, y, z, w > 0);
  // A target region maps a structure back without a clause.
  struct pair p = {0, 0};
#pragma omp target
#pragma omp parallel for lastprivate(p)
  for (int i = 0; i < 20; i++) {
    p.first = i;
    p.second = i / 2.0;
  }
  printf("last structure %d %g\n", p.first, p.second);
  int i = 5, j = 5, k = 1, m = 3, unused = 4;
#pragma omp target parallel for num_threads(4) lastprivate(i) map(tofrom : i)
  for (i = 0; i < 10; i++)
    ;
#pragma omp target teams distribute parallel for lastprivate(j) map(tofrom : j)
  for (j = 30; j > 1; j -= 3)
    ;
#pragma omp target teams distribute parallel for collapse(2) lastprivate(k, m) \
    map(tofrom : k, m)
  for (k = 0; k < 4; k++)
    for (m = 0; m < 7; m += 2)
      ;
#pragma omp target parallel for lastprivate(unused) map(tofrom : unused)
  for (unused = 0; unused < none; unused++)
    ;
  printf("last indices %d %d %d %d\n", i, j, k, m);
}

int main(void) {
  iteration_spaces();
  index_ranges();
  separate_directives();
  collapsed_loops();
  inner_loops();
  last_values();
  return 0;
}
