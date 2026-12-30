#include <stdio.h>

// Clang's program does not always notice which thread has the last iteration
// of a loop with a dynamic schedule.
static int in_parallel_region(int n) {
  int bad = 0;
#pragma omp parallel num_threads(4) reduction(+ : bad)
  for (int round = 0; round < 50; round++) {
    static int last, sum;
    int step = 1;
#pragma omp for lastprivate(last) linear(step : 2) schedule(dynamic, 2)
    for (int i = round; i < round + n; i++)
      last = i;
#pragma omp for lastprivate(sum) schedule(nonmonotonic : dynamic)
    for (int i = 0; i < n; i++)
      sum = i * 2;
    bad += last != round + n - 1 || sum != 2 * n - 2;
#pragma omp barrier
  }
  return bad;
}

int main(void) {
  const int bad = in_parallel_region(5);
  if (bad > 0)
    printf("%d wrong results\n", bad);
  return 0;
}
