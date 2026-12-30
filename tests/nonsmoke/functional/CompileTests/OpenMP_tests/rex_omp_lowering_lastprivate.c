#include <stdio.h>
/* The copy of the last iteration or section goes to the original variable. */
static int side(int limit) {
  int i, x = -1;
#pragma omp parallel for lastprivate(i, x) num_threads(3)
  for (i = limit; i > 0; i -= 3)
    x = i;
  return i * 100 + x;
}
int main(void) {
  int i, j, k, last = 7, both = 5, table[3] = {0, 0, 0};
#pragma omp parallel for lastprivate(i) num_threads(2)
  for (i = 0; i < 10; i++)
    ;
  printf("index %d\n", i);
#pragma omp parallel for lastprivate(i) schedule(monotonic : dynamic, 3) num_threads(4)
  for (i = 0; i <= 20; i += 3)
    ;
  printf("dynamic index %d\n", i);
#pragma omp parallel for lastprivate(i, last) schedule(static, 2) num_threads(4)
  for (i = 0; i < 21; i += 2)
    last = i;
  printf("chunked %d %d\n", i, last);
#pragma omp parallel for lastprivate(last)
  for (i = 0; i < 0; i++)
    last = -3;
  printf("no iteration %d\n", last);
#pragma omp parallel for lastprivate(last)
  for (i = 0; i < 1; i++)
    last = 42;
  printf("one iteration %d\n", last);
#pragma omp parallel for lastprivate(table) private(k) num_threads(3)
  for (i = 0; i < 9; i++)
    for (k = 0; k < 3; k++)
      table[k] = i * 10 + k;
  printf("array %d %d %d\n", table[0], table[1], table[2]);
#pragma omp parallel for collapse(2) lastprivate(i, j, last) num_threads(3)
  for (i = 0; i < 4; i++)
    for (j = 9; j >= 0; j -= 2) {
      last = i * 10 + j;
      if (j == 1)
        continue;
    }
  printf("collapsed %d %d %d\n", i, j, last);
#pragma omp parallel num_threads(4)
  {
#pragma omp sections firstprivate(both) lastprivate(both, last)
    {
#pragma omp section
      last = both;
#pragma omp section
      {
        both += 1;
        last = both * 2;
      }
    }
#pragma omp for firstprivate(both) lastprivate(both)
    for (i = 0; i < 8; i++)
      both = i == 7 ? both + 1 : both;
  }
  printf("both %d %d\n", both, last);
  printf("down %d\n", side(10));
  return 0;
}
