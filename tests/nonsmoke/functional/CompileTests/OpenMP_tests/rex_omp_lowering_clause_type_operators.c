// Clauses can ask for the size and the alignment of types.
#include <stdio.h>

typedef struct {
  char name[2];
  int value;
} item;
enum { WIDTH = 3 };

static int threads(int n, float limit) {
  int count = 0;
#pragma omp parallel num_threads(sizeof(char[2])) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(_Alignof(item)) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(                                              \
        sizeof(char *[WIDTH]) / sizeof(char *)) if (sizeof(item[WIDTH][2]) ==  \
                                                        6 * sizeof(item))      \
    reduction(+ : count)
  count += 100;
#pragma omp parallel num_threads(2) if (1.0e-3L < limit) reduction(+ : count)
  count += 1000;
#pragma omp parallel for schedule(static, sizeof(int[2]) / sizeof(int))        \
    reduction(+ : count)
  for (int i = 0; i < n; ++i)
    count += 10000;
  return count;
}

int main(void) {
  printf("%d %d\n", threads(3, 1), threads(2, 0));
  return 0;
}
