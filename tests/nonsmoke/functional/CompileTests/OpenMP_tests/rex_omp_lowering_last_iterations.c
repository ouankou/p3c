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

static int in_teams(int n) {
  int bad = 0;
  for (int round = 0; round < 20; round++) {
    int last = 0;
#pragma omp teams distribute parallel for num_teams(3) num_threads(2)          \
    lastprivate(last) dist_schedule(static, 5) schedule(dynamic, 2)
    for (int i = 0; i < n; i++)
      last = i;
    bad += last != n - 1;
  }
  return bad;
}

int main(void) {
  const int bad = in_parallel_region(5) + in_teams(300);
  if (bad > 0)
    printf("%d wrong results\n", bad);
  return 0;
}
