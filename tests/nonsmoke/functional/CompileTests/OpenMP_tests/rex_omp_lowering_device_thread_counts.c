// Target regions whose number of threads is known only when the program runs
#include <omp.h>
#include <stdio.h>

static int region(int threads) {
  int result = 0;
#pragma omp target parallel map(from : result) num_threads(threads)
  if (omp_get_thread_num() == 0)
    result = omp_get_num_threads();
  return result;
}

static int loop(int threads, int teams, int limit) {
  int total = 0;
#pragma omp target teams distribute parallel for reduction(+ : total)          \
    num_threads(threads * 2) num_teams(teams) if (target : limit > 10)
  for (int i = 0; i < limit; i++)
    total += i;
  return total;
}

int main(void) {
  printf("%d %d\n", region(3), region(1));
  printf("%d %d\n", loop(2, 2, 100), loop(1, 1, 7));
  return 0;
}
