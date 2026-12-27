// Reductions in kernels: operators, types, the initial value, and variables
// that are on the device already.
#include <stdbool.h>
#include <stdio.h>

void sums(void) {
  int n = 200, s = 5, a[200];
  double d = 0.5;
  float f = 1;
  for (int i = 0; i < n; i++)
    a[i] = i % 7;
#pragma omp target teams distribute parallel for reduction(+ : s) map(to : a)
  for (int i = 0; i < n; i++)
    s += a[i];
#pragma omp target teams distribute parallel for reduction(+ : d)              \
    map(tofrom : d)
  for (int i = 0; i < n; i++)
    d += a[i] * 0.5;
#pragma omp target parallel for reduction(+ : f)
  for (int i = 0; i < n; i++)
    f += a[i];
#pragma omp target teams distribute parallel for reduction(+ : s, d)           \
    num_teams(3)
  for (int i = 0; i < n; i++) {
    s += i;
    d += 0.5;
  }
#pragma omp target teams distribute parallel for reduction(+ : s)
  for (int i = n; i < n; i++)
    s++;
  printf("sums %d %g %g\n", s, d, f);
}

void operators(void) {
  int n = 211, a[211];
  for (int i = 0; i < n; i++)
    a[i] = (i * 71) % 257 - 100;
  char c = 1;
  signed char sc = 1;
  unsigned char uc = 3;
  short sh = 5;
  unsigned short us = 7;
  int i1 = 9, low = 1000;
  unsigned u = 0;
  long l = 3;
  unsigned long ul = 0;
  long long ll = 4;
  unsigned long long ull = ~0ULL;
  float f = 0.5f;
  double d = 1e9, product = 1;
  bool all = true, any = false;
#pragma omp target teams distribute parallel for reduction(                    \
        + : c, sc, uc, sh, us, i1, l) reduction(| : u) reduction(^ : ul)       \
    reduction(max : ll, f) reduction(min : d, low) reduction(& : ull)          \
    reduction(&& : all) reduction(|| : any) map(to : a) num_teams(8)
  for (int i = 0; i < n; i++) {
    c += 1;
    sc += 2;
    uc += 1;
    sh += a[i];
    us += 3;
    i1 += a[i];
    l -= a[i];
    u |= 1u << (i % 30);
    ul ^= (unsigned long)a[i] << 20;
    if (a[i] * 1000000000LL > ll)
      ll = a[i] * 1000000000LL;
    f = f > a[i] ? f : a[i];
    d = d < a[i] ? d : a[i];
    if (a[i] < low)
      low = a[i];
    ull &= ~(1ULL << (i % 60));
    all = all && a[i] < 200;
    any = any || a[i] == 13;
  }
#pragma omp target parallel for reduction(* : product) num_threads(7)
  for (int i = 1; i <= 15; i++)
    product *= i;
  printf("operators %d %d %d %d %d %d %ld %u\n", c, sc, uc, sh, us, i1, l, u);
  printf("operators %lu %lld %g %g %d %llx %d %d %.0f\n", ul, ll, f, d, low,
         ull, all, any, product);
}

void nested_directives(void) {
  int n = 20, s = 5, t = 7, y = 11, z = 13, u = 1;
#pragma omp target
#pragma omp teams distribute parallel for reduction(+ : s)
  for (int i = 0; i < n; i++)
    s += i;
#pragma omp target map(tofrom : t)
#pragma omp parallel for reduction(+ : t)
  for (int i = 0; i < n; i++)
    t += i;
#pragma omp target firstprivate(y)
  {
#pragma omp parallel for reduction(+ : y) if (n > 3)
    for (int i = 0; i < n; i++)
      y += i;
  }
#pragma omp target defaultmap(tofrom : scalar)
#pragma omp parallel for reduction(+ : z)
  for (int i = 0; i < n; i++)
    z += i;
#pragma omp target teams map(tofrom : u) reduction(+ : u)
#pragma omp distribute parallel for reduction(+ : u)
  for (int i = 0; i < n; i++)
    u += i;
  printf("nested %d %d %d %d\n", t, y, z, u);
}

void variables_on_the_device(void) {
  int s = 1, m = 0, a[10];
  for (int i = 0; i < 10; i++)
    a[i] = i;
#pragma omp target data map(tofrom : s, a, m)
  {
#pragma omp target teams distribute parallel for reduction(+ : s)              \
    map(tofrom : s)
    for (int i = 0; i < 10; i++)
      s += a[i];
#pragma omp target map(tofrom : s)
    {
      a[0] = s;
      s *= 2;
    }
#pragma omp target teams distribute parallel for reduction(max : m)
    for (int i = 0; i < 10; i++)
      m = m > a[i] ? m : a[i];
#pragma omp target map(tofrom : m)
    a[1] = m;
  }
  printf("on the device %d %d %d %d\n", s, m, a[0], a[1]);
}

int main(void) {
  sums();
  operators();
  nested_directives();
  variables_on_the_device();
  return 0;
}
