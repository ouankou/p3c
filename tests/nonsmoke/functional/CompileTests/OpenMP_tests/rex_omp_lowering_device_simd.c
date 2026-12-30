#include <stdio.h>

// Combined target directives with simd and loop constructs
#define N 100

int main(void) {
  static float a[N], b[N];
  int sum = 0, last, n = N;
#pragma omp target teams distribute parallel for simd map(tofrom : a)          \
    safelen(8) reduction(+ : sum) num_teams(2)
  for (int i = 0; i < n; i++) {
    a[i] = i * 0.5f;
    sum += i;
  }
  printf("%d %.1f\n", sum, a[N - 1]);
#pragma omp target simd map(tofrom : a) map(to : b) reduction(+ : sum)         \
    private(last) simdlen(4)
  for (int i = 0; i < n; i++) {
    a[i] += b[i] + 1;
    last = i;
    sum += last;
  }
  printf("%d %.1f\n", sum, a[N - 1]);
#pragma omp target parallel for simd map(tofrom : a) num_threads(3)
  for (int i = 0; i < n; i++)
    a[i] *= 2;
#pragma omp target teams distribute simd map(tofrom : a)                       \
    reduction(+ : sum) if (target : n > 5)
  for (int i = 0; i < n; i++) {
    a[i] -= 1;
    sum++;
  }
  printf("%d %.1f\n", sum, a[N - 1]);
#pragma omp target teams loop map(tofrom : b) reduction(+ : sum) collapse(2)
  for (int i = 0; i < 10; i++)
    for (int j = 0; j < 10; j++) {
      b[10 * i + j] = i - j;
      sum += i;
    }
  printf("%d %.1f\n", sum, b[13]);
#pragma omp target parallel loop map(tofrom : b)
  for (int i = 0; i < n; i++)
    b[i] += 1;
#pragma omp target map(tofrom : b)
#pragma omp teams
#pragma omp loop
  for (int i = 0; i < n; i++)
    b[i] += 1;
#pragma omp target teams map(tofrom : b, sum) reduction(+ : sum)
#pragma omp distribute parallel for simd reduction(+ : sum)
  for (int i = 0; i < n; i++)
    sum += b[i];
#pragma omp target teams distribute parallel for simd map(                     \
        tofrom : b) if (target : n < 5) if (parallel : n > 5) if (simd : n >   \
                                                                      6)
  for (int i = 0; i < n; i++)
    b[i] += 1;
  printf("%d %.1f\n", sum, b[13]);
#pragma omp target simd map(tofrom : b) if (n < 5) collapse(2) private(last)
  for (int i = 0; i < 10; i++)
    for (int j = 0; j < 10; j++) {
      last = j;
      b[10 * i + j] += last;
    }
  printf("%d %.1f\n", sum, b[13]);
  return 0;
}
