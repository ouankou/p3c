#include <stdio.h>
/* The default clause decides the attribute of the variables that a region uses without naming them. */
int main(void) {
  int a = 1, b = 2, sum = 0, last = 0;
  static int s = 3;
  int v[3] = {1, 2, 3};
  int *p = v;
#pragma omp parallel default(firstprivate) shared(sum) num_threads(2)
  {
    a += 5;
    v[1] += a;
    p = &a;
#pragma omp atomic
    sum += *p + v[1];
  }
  printf("%d %d %d %d %d\n", a, v[1], sum, s, *p);
#pragma omp parallel default(private) shared(sum) num_threads(2)
  {
    a = 3;
    int inner = 4;
#pragma omp for reduction(+ : sum)
    for (b = 0; b < 4; b++)
      sum += a + inner;
  }
  printf("%d %d %d\n", a, b, sum);
#pragma omp parallel for default(firstprivate) lastprivate(last) reduction(+ : sum)
  for (int i = 0; i < 6; i++) {
    b += i;
    last = a + i;
    sum += last;
  }
  printf("%d %d %d\n", b, last, sum);
  // The clauses of the inner regions update the copies of the outer one.
#pragma omp parallel default(firstprivate) num_threads(2)
  {
#pragma omp parallel for reduction(+ : sum) num_threads(3)
    for (int i = 0; i < 6; i++)
      sum += i;
#pragma omp parallel for lastprivate(last) num_threads(3)
    for (int i = 0; i < 6; i++)
      last = i;
#pragma omp critical
    printf("inner %d %d\n", last, sum);
  }
  printf("%d %d\n", last, sum);
  return 0;
}
