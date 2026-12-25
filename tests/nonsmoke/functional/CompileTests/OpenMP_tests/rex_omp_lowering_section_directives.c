// A section can contain other directives.
#include <omp.h>
#include <stdio.h>

int main(void) {
  int sum = 0, last = 0, x = 2;
  omp_set_dynamic(0);
  omp_set_max_active_levels(3);
#pragma omp parallel num_threads(2) shared(sum, last, x)
  {
#pragma omp sections firstprivate(x) lastprivate(last) reduction(+ : sum)
    {
#pragma omp section
      {
        x += 1;
#pragma omp parallel for num_threads(2) reduction(+ : sum)
        for (int i = 0; i < 10; i++)
          sum += 1;
        last = x;
      }
#pragma omp section
#pragma omp critical
      sum += 100;
#pragma omp section
      {
#pragma omp task shared(sum) if (0)
        sum += 1000;
#pragma omp taskwait
        last = 77;
      }
    }
  }
  printf("%d %d %d\n", sum, last, x);
  return 0;
}
