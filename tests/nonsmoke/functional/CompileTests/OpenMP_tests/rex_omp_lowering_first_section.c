// The directive of the first section is optional.
#include <stdio.h>

int main(void) {
  int a = 0, b = 0, c = 0, last = 0, sum = 0;
#pragma omp parallel sections num_threads(2) lastprivate(last)                 \
    reduction(+ : sum)
  {
    {
      a = 1;
      sum += 1;
      last = 1;
    }
#pragma omp section
    {
      b = 2;
      sum += 2;
      last = 2;
    }
  }
  printf("%d %d %d %d\n", a, b, last, sum);

#pragma omp parallel num_threads(3)
  {
#pragma omp sections
    {
      a += 1;
    }
#pragma omp sections nowait
    {
      for (int i = 0; i < 3; i++)
        b += i;
#pragma omp section
      if (a)
        c += 5;
    }
#pragma omp barrier
#pragma omp sections
    {
#pragma omp critical
      a += 10;
#pragma omp section
#pragma omp critical
      a += 20;
    }
  }
  printf("%d %d %d\n", a, b, c);
  return 0;
}
