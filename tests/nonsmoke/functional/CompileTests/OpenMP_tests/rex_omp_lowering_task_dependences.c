#include <omp.h>
#include <stdio.h>
/* Dependences between tasks, and tasks that a final task creates. */
struct pair {
  int first, second;
};
static void spin(void) {
  for (volatile int k = 0; k < 20000; k++)
    ;
}
static int chain(int n, int *values) {
  int wrong = 0;
  struct pair p = {0, 0};
  int grid[3][4] = {{0}};
#pragma omp parallel num_threads(4)
#pragma omp single
  {
    for (int i = 1; i < n; i++)
#pragma omp task depend(in : values[i - 1]) depend(out : values[i]) firstprivate(i)
    {
      spin();
      values[i] = values[i - 1] + 1;
    }
#pragma omp task depend(in : values[n - 1 : 1]) depend(inout : p.second)
    p.second = values[n - 1];
#pragma omp task depend(in : p.second) depend(out : grid[1][2 : 2]) if (n > 100)
    {
      grid[1][2] = p.second + 1;
    }
    if (grid[1][2] != n)
      wrong++;
#pragma omp task depend(inoutset : grid) shared(grid)
    grid[0][0] = 1;
#pragma omp task depend(inoutset : grid) shared(grid)
    grid[0][1] = 2;
#pragma omp task depend(in : grid) shared(grid, wrong)
    if (grid[0][0] + grid[0][1] != 3)
      wrong++;
  }
  return wrong * 100 + p.second;
}
int main(void) {
  int bad = 0, outer = 0, inner = 0, plain = 0;
  int values[20] = {0};
  for (int r = 0; r < 20; r++) {
    int x = 0, y = 0;
#pragma omp parallel num_threads(4)
#pragma omp single
    {
#pragma omp task shared(x) depend(out : x)
      {
        spin();
        x = 2;
      }
#pragma omp task shared(x, y) depend(in : x) depend(out : y)
      y = x + 1;
#pragma omp task shared(y, bad) depend(in : y)
      if (y != 3) {
#pragma omp atomic
        bad++;
      }
    }
  }
  printf("%d %d\n", bad, chain(20, values));
#pragma omp parallel num_threads(4)
#pragma omp single
  {
#pragma omp task final(bad == 0) shared(outer, inner)
    {
      outer = omp_in_final();
#pragma omp task shared(inner)
      inner = omp_in_final();
#pragma omp taskwait
    }
#pragma omp task final(0) shared(plain)
    plain = omp_in_final();
  }
  printf("%d %d %d\n", !!outer, !!inner, !!plain);
  return 0;
}
