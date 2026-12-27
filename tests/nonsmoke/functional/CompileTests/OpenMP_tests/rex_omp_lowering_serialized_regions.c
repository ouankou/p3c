// A parallel region with a false condition has a team of one thread, also
// inside of another parallel region.
#include <omp.h>
#include <stdio.h>

int main(void) {
  int size = 10, level = -1, active = -1;
  int iterations = 0, singles = 0, visits = 0, wrong = 0;
#pragma omp parallel if (size > 100)
  {
    level = omp_get_level();
    active = omp_in_parallel();
  }
  printf("level %d %d\n", level, active);

#pragma omp parallel num_threads(4) reduction(+ : iterations)
  {
#pragma omp parallel for if (size > 100) reduction(+ : iterations)
    for (int i = 0; i < 100; i++)
      iterations++;
  }
  printf("iterations %d\n", iterations);

#pragma omp parallel num_threads(4)
  {
#pragma omp parallel if (size > 100) num_threads(3)
    {
      if (omp_get_thread_num() != 0 || omp_get_num_threads() != 1) {
#pragma omp atomic
        wrong++;
      }
#pragma omp single
      {
#pragma omp atomic
        singles++;
      }
    }
  }
  printf("singles %d %d\n", singles, wrong);

  // The other threads don't reach this barrier.
#pragma omp parallel num_threads(4)
  {
    if (omp_get_thread_num() == 2) {
#pragma omp parallel if (size > 100)
      {
#pragma omp barrier
        visits++;
      }
    }
  }
  printf("visits %d\n", visits);
  return 0;
}
