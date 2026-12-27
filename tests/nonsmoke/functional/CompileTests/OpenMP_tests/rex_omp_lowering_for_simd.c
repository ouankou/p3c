/* A loop of a thread team whose iterations may also use vectors */
#include <stdio.h>

int main(void) {
  int sum = 0, last = -1, step = 0, largest = -1;
  _Alignas(16) float a[40];
  float b[40], total = 0;
#pragma omp parallel num_threads(3)
  {
#pragma omp for simd safelen(4) simdlen(4) aligned(a : 16)                     \
    reduction(+ : sum) lastprivate(last) schedule(static, 4)
    for (int i = 0; i < 40; i++) {
      a[i] = i;
      sum += i;
      last = i;
    }
#pragma omp for simd collapse(2) nowait
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 8; j++)
        b[i * 8 + j] = i + j;
  }
#pragma omp parallel for simd num_threads(2) linear(step : 2)                  \
    if (parallel : sum > 0) reduction(max : largest) if (simd : sum > 0)
  for (int i = 0; i < 40; i++) {
    a[i] += b[i];
    step += 2;
    largest = largest > i ? largest : i;
  }
#pragma omp parallel for simd simdlen(4) schedule(static) aligned(a : 16)      \
    num_threads(3) nontemporal(b)
  for (int i = 0; i < 40; i++)
    b[i] = 2 * a[i];
#pragma omp parallel for simd collapse(2) safelen(8) reduction(+ : total)      \
    num_threads(2)
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 8; j++)
      total += b[i * 8 + j];
  for (int i = 0; i < 40; i++)
    total += a[i];
  printf("%d %d %d %d %g\n", sum, last, step, largest, total);
  return 0;
}
