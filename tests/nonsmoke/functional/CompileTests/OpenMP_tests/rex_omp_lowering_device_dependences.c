// Dependences of target directives. The program checks its results, since a
// missing dependence shows only if the tasks happen to run in another order.
#include <stdio.h>

void spend_time(void) {
  for (volatile int k = 0; k < 3000000; k++)
    ;
}

int region(void) {
  int x = 0, seen = 0;
#pragma omp parallel
#pragma omp single
  {
#pragma omp task depend(out : x) shared(x)
    {
      spend_time();
      x = 5;
    }
#pragma omp target depend(inout : x) map(tofrom : x)
    x *= 3;
#pragma omp task depend(in : x) shared(x, seen)
    seen = x;
  }
  return seen == 15;
}

int data_directives(void) {
  int x = 0, y = 1, a[10] = {0}, n = 10;
#pragma omp parallel
#pragma omp single
  {
#pragma omp task depend(out : a[2]) shared(a)
    {
      spend_time();
      a[2] = 5;
    }
#pragma omp target enter data map(to : a) depend(inout : a[2])
#pragma omp target parallel for depend(inout : a[2])
    for (int i = 0; i < n; i++)
      a[i] += i;
#pragma omp target update from(a) depend(in : a[2]) depend(out : y)
#pragma omp task depend(inout : y) shared(a, y)
    {
      spend_time();
      y = a[2];
    }
#pragma omp target exit data map(release : a) depend(in : y)
#pragma omp taskwait depend(in : y)
    x = y;
  }
  return x == 7 && y == 7 && a[9] == 9;
}

int main(void) {
  int right = 0;
  for (int i = 0; i < 5; i++)
    right += region() + data_directives();
  if (right != 10)
    fprintf(stderr, "%d results are right instead of 10\n", right);
  return 0;
}
