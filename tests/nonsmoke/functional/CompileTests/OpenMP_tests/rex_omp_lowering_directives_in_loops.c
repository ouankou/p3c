// Directives in the body of a loop directive move with the body.
#include <stdio.h>

static void atomics(int n) {
  int sum = 0, chunked = 0, dynamic = 0, collapsed = 0;
#pragma omp parallel num_threads(3)
  {
#pragma omp for
    for (int i = 0; i < n; i++)
#pragma omp atomic
      sum += i;
#pragma omp for schedule(static, 2)
    for (int i = 0; i < n; i++) {
#pragma omp atomic
      chunked += i;
    }
#pragma omp for schedule(dynamic, 2)
    for (int i = 0; i < n; i++) {
#pragma omp atomic
      dynamic += i;
    }
#pragma omp for collapse(2)
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 3; j++) {
#pragma omp atomic
        collapsed += i * j;
      }
  }
  printf("atomics %d %d %d %d\n", sum, chunked, dynamic, collapsed);
}

static void criticals(int n) {
  int count = 0, sum = 0, i;
#pragma omp parallel for num_threads(3)
  for (i = 0; i < n; i++) {
    if (i % 2 == 0) {
#pragma omp critical(counter)
      {
        count++;
#pragma omp flush
      }
    }
#pragma omp critical
    sum += i;
  }
  printf("criticals %d %d\n", count, sum);
}

// The tasks have copies of the index.
static void tasks(int n) {
  int sum = 0, collapsed = 0;
#pragma omp parallel for num_threads(3)
  for (int i = 0; i < n; i++) {
#pragma omp task shared(sum)
#pragma omp atomic
    sum += i;
  }
#pragma omp parallel for collapse(2) num_threads(3)
  for (int i = 0; i < n; i++)
    for (int j = 2; j > 0; j--) {
#pragma omp taskgroup
      {
#pragma omp task shared(collapsed)
#pragma omp critical
        collapsed += i * 10 + j;
      }
    }
  printf("tasks %d %d\n", sum, collapsed);
}

// The bounds and the body of the inner loops use the index of the outer one.
static void loops(int n) {
  int count = 0, sum = 0, deep = 0;
#pragma omp parallel for num_threads(3) reduction(+ : count)
  for (int i = 0; i < n; i++) {
    int part = 0;
#pragma omp parallel for num_threads(2) reduction(+ : part)
    for (int j = i; j < n; j++)
      part += i * n + j;
    count += part;
#pragma omp parallel for num_threads(2) schedule(dynamic, i + 1)
    for (int j = 0; j < 4; j++) {
#pragma omp atomic
      sum += i * j;
#pragma omp parallel for num_threads(2)
      for (int k = j; k <= i; k++)
#pragma omp atomic
        deep += i * 100 + j * 10 + k;
    }
  }
  printf("loops %d %d %d\n", count, sum, deep);
}

int main(void) {
  atomics(11);
  criticals(11);
  tasks(11);
  loops(7);
  return 0;
}
