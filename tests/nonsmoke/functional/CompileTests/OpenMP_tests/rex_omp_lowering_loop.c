#include <stdio.h>

// The construct around a loop construct, or the bind clause, decides which
// threads share the loop.
#define N 40

int main(void) {
  static int a[N][N];
  int sum = 0, i, last = 0;
#pragma omp parallel loop reduction(+ : sum) lastprivate(i) num_threads(3)
  for (i = 0; i < N; i++)
    sum += i;
  printf("%d %d\n", sum, i);
#pragma omp teams loop collapse(2) num_teams(2) reduction(+ : sum) private(last)
  for (int k = 0; k < N; k++)
    for (int l = 0; l < N; l++) {
      last = k * l;
      a[k][l] = last;
      sum += last;
    }
  printf("%d\n", sum);
#pragma omp teams loop num_teams(2)
  for (int k = 0; k < N; k++) {
#pragma omp parallel for num_threads(2)
    for (int l = 0; l < N; l++)
      a[k][l]++;
  }
#pragma omp teams num_teams(2)
#pragma omp loop
  for (int k = 0; k < N; k++)
    a[k][0] += k;
#pragma omp parallel num_threads(3) private(i)
  {
#pragma omp loop bind(parallel)
    for (int k = 0; k < N; k++) {
      int own = 0;
#pragma omp loop bind(thread) reduction(+ : own) lastprivate(i)
      for (i = 0; i < N; i += 7)
        own += i;
      a[k][1] += own + i;
    }
#pragma omp loop
    for (int k = 0; k < N; k++)
      a[k][2] *= 2;
  }
  sum = 0;
  for (int k = 0; k < N; k++)
    for (int l = 0; l < N; l++)
      sum += a[k][l] * (l + 1);
  printf("%d\n", sum);
#pragma omp loop bind(thread)
  for (i = 0; i < N; i++)
    a[i][0] = i;
  printf("%d\n", a[N - 1][0]);
  return 0;
}
