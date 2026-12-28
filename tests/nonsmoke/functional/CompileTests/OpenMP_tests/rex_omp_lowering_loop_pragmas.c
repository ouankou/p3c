#include <stdio.h>

// The loop of a directive can have its own pragmas.

#define COUNT 64
#define UNROLL _Pragma("unroll 2")

int main(void) {
  int values[COUNT], sum = 0, last = -1, i;
  for (i = 0; i < COUNT; ++i)
    values[i] = i;

#pragma omp parallel for reduction(+ : sum)
#pragma unroll 2
  for (int i = 0; i < COUNT; ++i)
    sum += values[i];
#pragma omp parallel
#pragma omp for schedule(dynamic, 3) reduction(+ : sum)
#pragma clang loop unroll(enable) vectorize(enable)
#pragma clang loop interleave(enable)
  for (int i = 0; i < COUNT; ++i)
    sum += values[i];
#pragma omp parallel for reduction(+ : sum)
  UNROLL
  for (int i = 0; i < COUNT; ++i)
    sum += values[i];
#pragma omp parallel
#pragma GCC ivdep
#pragma omp for reduction(+ : sum)
#pragma GCC ivdep
  for (int i = 0; i < COUNT; ++i)
    sum += values[i];
  printf("loops: %d\n", sum);

#pragma omp parallel for collapse(2) reduction(+ : sum)
#pragma unroll 2
  for (int i = 0; i < 8; ++i)
#pragma clang loop vectorize(enable)
    for (int j = 0; j < 8; ++j)
      sum += values[i * 8 + j];
#pragma omp parallel for reduction(+ : sum) lastprivate(last)
#pragma nounroll
  for (int i = 0; i < 8; ++i)
#pragma clang loop vectorize(enable)
    for (int j = 0; j < 8; ++j)
      sum += last = values[i * 8 + j];
#pragma omp tile sizes(4)
#pragma nounroll
  for (int i = 0; i < COUNT; ++i)
#pragma unroll 3
    for (int j = 0; j < 3; ++j)
      sum += values[i];
  printf("nested loops: %d %d\n", sum, last);

#pragma omp parallel
#pragma omp for ordered schedule(dynamic, 3)
#pragma nounroll
  for (int i = COUNT - 1; i >= 0; i -= 7)
#pragma omp ordered
    printf("%d ", i);
  printf("\n");

  if (sum > 0)
#pragma omp parallel for reduction(+ : sum) lastprivate(i)
  // a comment
#pragma GCC unroll 4
#ifdef COUNT
#pragma GCC ivdep
#endif
    for (i = 0; i < COUNT; ++i)
      sum += values[i] % 2;
  else
    sum = 0;
  printf("%d %d\n", sum, i);
  return 0;
}
