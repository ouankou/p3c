// Clauses that say when or how well a loop can use vectors
#include <stdio.h>

static float run(int n, int parts) {
  _Alignas(64) float a[32], b[32], c[32], sum = 0;
  for (int i = 0; i < 32; ++i) {
    a[i] = i * 5 + 11;
    b[i] = i + 2;
    c[i] = 0;
  }

#pragma omp simd if (n > 16)
  for (int i = 0; i < n; ++i)
    c[i] = a[i] * 2.0f - b[i];

#pragma omp simd if (simd : n > 16) reduction(+ : sum)
  for (int i = 0; i < n; ++i)
    sum += c[i];

#pragma omp simd order(concurrent) aligned(a, b : 64) nontemporal(c)
  for (int i = 0; i < n; ++i)
    c[i] = a[i] + b[i];

#pragma omp simd if (parts)
  for (int i = 0; i < n; ++i)
    a[i] = c[i] * b[i];

  float total = 0;
#pragma omp simd collapse(2) reduction(+ : total) if (parts)
  for (int k = 0; k < 3; ++k)
    for (int i = 0; i < n; ++i)
      total += a[i];

  float result = sum * 3.0f + total;
  for (int i = 0; i < 32; ++i)
    result += a[i] * 5.0f + c[i];
  return result;
}

int main(void) {
  printf("%g %g %g\n", run(32, 1), run(7, 0), run(0, 1));
  return 0;
}
