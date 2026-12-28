#include <stdio.h>

// A loop can have its own pragmas behind an OpenMP directive.

#define UNROLL _Pragma("unroll 2")

int main(void) {
  int n = 2, sum = 0;

#pragma omp parallel for num_threads(n) reduction(+ : sum)
#pragma unroll 2
  for (int i = 0; i < 20; ++i)
    sum += i;
#pragma omp parallel num_threads(n + 1)
#pragma omp for schedule(static, n) reduction(+ : sum)
#pragma clang loop unroll(enable) vectorize(enable)
#pragma clang loop interleave(enable)
  for (int i = 0; i < 20; ++i)
    sum += i;
#pragma omp parallel for num_threads(n) reduction(+ : sum)
  UNROLL
  for (int i = 0; i < 20; ++i)
    sum += i;
#pragma omp parallel num_threads(n)
#pragma omp for schedule(dynamic, n) reduction(+ : sum)
#if __STDC_VERSION__ > 1
#pragma nounroll
#endif
  for (int i = 0; i < 20; ++i)
    sum += i;

  printf("%d\n", sum);
  return 0;
}
