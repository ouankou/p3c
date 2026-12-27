// Directives in statements that have a label
#include <stdio.h>

static int blocks(int n) {
  int result = 0;
more:
  {
    int step = 2;
#pragma omp parallel num_threads(2) firstprivate(step) reduction(+ : result)
    {
      step++;
      result += step;
    }
    if (--n > 0)
      goto more;
  }
  return result;
}

static int loops(int n) {
  int result = 0, a[4] = {0, 0, 0, 0};
again:
  for (int k = 0; k < 2; k++) {
#pragma omp parallel for shared(a)
    for (int i = 0; i < 4; i++)
      a[i] += i + k;
  }
  if (--n > 0)
    goto again;
#pragma omp parallel num_threads(3) shared(a, result)
#pragma omp single
  for (int i = 0; i < 4; i++)
    result = result * 10 + a[i];
  return result;
}

static int branches(int kind) {
  int result = 1;
check:
  if (kind > 1) {
#pragma omp parallel num_threads(2)
#pragma omp critical
    result += kind;
  } else {
#pragma omp parallel sections num_threads(2) reduction(+ : result)
    {
#pragma omp section
      result += 5;
#pragma omp section
      result += 6;
    }
  }
  if (--kind > 0)
    goto check;
  return result;
}

static int tasks(void) {
  int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int n = 3;
  next:
    {
      int part = n * n;
#pragma omp task firstprivate(part) shared(result)
      {
#pragma omp atomic
        result += part;
      }
      if (--n > 0)
        goto next;
    }
  }
  return result;
}

int main(void) {
  printf("%d %d %d %d\n", blocks(3), loops(2), branches(3), tasks());
  return 0;
}
