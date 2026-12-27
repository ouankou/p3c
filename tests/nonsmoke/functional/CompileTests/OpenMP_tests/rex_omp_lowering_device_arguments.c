// The arguments of kernels: the order of the parameters, variables without a
// clause, private copies, and parts of arrays.
#include <stdio.h>
#include <stdlib.h>
#define N 40

int global[N];

static long digest(const int *values, int count) {
  long result = 0;
  for (int i = 0; i < count; i++)
    result = (result * 31 + values[i]) % 1000003;
  return result;
}

void implicit_arguments(void) {
  int a[N], b[N], n = N, k = 3;
  for (int i = 0; i < N; i++) {
    a[i] = i;
    b[i] = 2 * i;
    global[i] = 1;
  }
#pragma omp target teams distribute parallel for
  for (int i = 0; i < n; i++)
    a[i] += b[i] * k;
#pragma omp target parallel for map(to : b)
  for (int i = 0; i < n; i++)
    a[i] += b[i];
#pragma omp target teams distribute parallel for map(from : b[0 : n])
  for (int i = 0; i < n; i++) {
    b[i] = global[i] + a[i];
    global[i] = -i;
  }
  printf("implicit %ld %ld %ld\n", digest(a, N), digest(b, N),
         digest(global, N));
}

void region_in_parallel(void) {
  int a[N], b[N], n = N;
  for (int i = 0; i < N; i++) {
    a[i] = i;
    b[i] = 2 * i;
  }
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp target parallel for
  for (int i = 0; i < n; i++)
    a[i] += b[i];
  printf("in parallel %ld\n", digest(a, N));
}

void scalars(void) {
  int n = 30, last = -1;
  double d = 1.5;
  float f = 2;
  char c = 3;
  long long wide = 1LL << 40;
  long out[4] = {0};
#pragma omp target teams distribute parallel for map(tofrom : last)
  for (int i = 0; i < n; i++)
    if (i == 17)
      last = i;
#pragma omp target teams distribute parallel for map(from : out)
  for (int i = 0; i < 4; i++)
    out[i] = i * (long)(d * 2) + (long)f + c + (wide >> 38);
  printf("scalars %d %ld %ld %ld %ld\n", last, out[0], out[1], out[2], out[3]);
}

void defaults(void) {
  int n = 30, last = 0, c = 4, out[9];
  int *p = out;
#pragma omp target teams distribute parallel for defaultmap(tofrom : scalar)
  for (int i = 0; i < n; i++)
    if (i == 12)
      last = i;
#pragma omp target defaultmap(tofrom : scalar) map(tofrom : p[0 : 9])
  {
    c = 7;
    for (int i = 0; i < 9; i++)
      p[i] = i + c;
  }
  printf("defaults %d %d %d\n", last, c, out[3]);
}

void private_copies(void) {
  struct pair {
    int x;
    int a[4];
  } v = {4, {0}};
  int n = 20, t = 7, u = 9, i, a[20], w[3] = {1, 2, 3}, scratch[3] = {5, 5, 5};
#pragma omp target teams distribute parallel for private(t) firstprivate(u, w) \
    map(from : a)
  for (i = 0; i < n; i++) {
    t = i * 2;
    a[i] = t + u + w[i % 3];
  }
  printf("private %ld %d %d\n", digest(a, n), t, u);
#pragma omp target teams distribute parallel for private(scratch)              \
    firstprivate(v) map(from : a)
  for (i = 0; i < n; i++) {
    scratch[i % 3] = i;
    v.a[1] = i;
    a[i] = scratch[i % 3] + v.x + v.a[1];
  }
  printf("private %ld %d %d\n", digest(a, n), scratch[1], v.a[1]);
}

// The loop gives its last values to an array that ends with the target region.
void results_in_the_region(void) {
  int n = 8, kept[2][2] = {{1, 2}, {3, 4}}, scratch[3], out[8];
#pragma omp target firstprivate(kept)
#pragma omp parallel for lastprivate(kept)
  for (int i = 0; i < n; i++)
    kept[i / 2 % 2][i % 2] = i;
#pragma omp target private(scratch) map(from : out)
#pragma omp parallel for lastprivate(scratch)
  for (int i = 0; i < n; i++) {
    scratch[0] = scratch[1] = scratch[2] = i;
    out[i] = scratch[i % 3] + scratch[2];
  }
  printf("in the region %d %d %ld\n", kept[0][0], kept[1][1], digest(out, n));
}

void sections(void) {
  int n = 30, a[30], *p = malloc(sizeof(int) * 30);
  for (int i = 0; i < n; i++) {
    a[i] = i;
    p[i] = -i;
  }
#pragma omp target teams distribute parallel for map(tofrom : a[10 : 10],      \
                                                         p[5 : 20])
  for (int i = 10; i < 20; i++) {
    a[i] += p[i - 5];
    p[i + 5] = 1;
  }
  printf("sections %ld %ld\n", digest(a, n), digest(p, n));
  free(p);
}

void elements(void) {
  int a[6] = {1, 2, 3, 4, 5, 6}, *p = a, b[3][4] = {{0}}, (*rows)[4] = b;
  double c[2][3][2] = {{{0}}};
#pragma omp target map(tofrom : a[2], b[1])
  {
    a[2] = 7;
    b[1][3] = 8;
  }
#pragma omp target map(tofrom : p[4], c[1][0 : 2][0 : 2])
  {
    p[4]++;
    c[1][1][1] = 3;
    c[1][0][0] = 2;
  }
#pragma omp target map(tofrom : b[2][1 : 2]) map(to : a[0 : 2])
  b[2][2] = a[1];
#pragma omp target map(tofrom : rows[1][1 : 2])
  rows[1][2] = 6;
  printf("elements %d %d %d %g %g %d %d\n", a[2], b[1][3], a[4], c[1][1][1],
         c[1][0][0], b[2][2], b[1][2]);
}

void sizes_of_launches(void) {
  int n = 600, a[600], on = 1;
  for (int i = 0; i < n; i++)
    a[i] = i;
#pragma omp target teams distribute parallel for num_teams(4)                  \
    thread_limit(16) schedule(static, 1) map(tofrom : a)
  for (int i = 0; i < n; i++)
    a[i] += 1;
#pragma omp target teams distribute parallel for if (on) device(0)             \
    map(tofrom : a)
  for (int i = 0; i < n; i++)
    a[i] *= 2;
#pragma omp target teams distribute parallel for num_threads(8)                \
    dist_schedule(static, 8) map(tofrom : a)
  for (int i = 0; i < n; i++)
    a[i] -= 1;
  printf("launches %ld\n", digest(a, n));
}

int main(void) {
  implicit_arguments();
  region_in_parallel();
  scalars();
  defaults();
  private_copies();
  results_in_the_region();
  sections();
  elements();
  sizes_of_launches();
  return 0;
}
