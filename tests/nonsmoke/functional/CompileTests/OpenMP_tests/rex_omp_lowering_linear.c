#include <stdio.h>
/* A linear variable has its start value plus the step for every iteration before. */
static long walk(int n, int step, int *data) {
  long sum = 0;
  int k = 5, i;
  int *p = data;
#pragma omp parallel for linear(k : step) linear(p) num_threads(4) reduction(+ : sum) schedule(static, 2)
  for (i = 0; i < n; i++) {
    sum += (long)k * i + *p;
    k += step;
    if (i % 3 == 0) {
      p++;
      continue;
    }
    p++;
  }
  return sum * 10000 + k * 100 + (p - data);
}
int main(void) {
  int data[20], k = 5, j = 100;
  long s = 0;
  for (int i = 0; i < 20; i++)
    data[i] = i * 3;
#pragma omp parallel for num_threads(4) linear(k : 2) reduction(+ : s)
  for (int i = 0; i < 10; i++) {
    s += k * i;
    k += 2;
  }
  printf("%d %ld\n", k, s);
  printf("%ld\n", walk(20, 3, data));
#pragma omp parallel num_threads(3)
#pragma omp for linear(j : -4) schedule(static, 1) reduction(+ : s)
  for (int i = 30; i > 0; i -= 7) {
    s += j;
    j -= 4;
  }
  printf("%d %ld\n", j, s);
#pragma omp parallel for linear(j)
  for (int i = 0; i < 0; i++)
    j++;
  printf("%d\n", j);
  unsigned long long begin = 10;
#pragma omp parallel for num_threads(3) linear(k : 3) reduction(+ : s)
  for (long long i = begin; i > 0; i -= 2) {
    s += k * i;
    k += 3;
  }
  printf("%d %ld\n", k, s);
  /* The value of the last iteration, if the loop doesn't change the variable */
  int line = 100;
#pragma omp parallel for num_threads(2) linear(line : 2) reduction(+ : s)
  for (int i = 0; i < 6; i++)
    s += line;
  printf("%d %ld\n", line, s);
  return 0;
}
