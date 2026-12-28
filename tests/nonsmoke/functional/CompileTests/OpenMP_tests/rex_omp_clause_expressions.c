#include <omp.h>
#include <stdio.h>

// The expressions of clauses can be anything that the language allows.

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define TWO 2

struct size {
  int count;
};
typedef unsigned long word;

static int calls;
static int next(void) { return ++calls + 1; }

int main(void) {
  int n = 3, threads = 0, sum = 0;
  struct size size = {2}, *pointer = &size;
  void *address = &size;
  int array[n];
  array[0] = 1;

#pragma omp parallel num_threads(((struct size *)address)->count)
#pragma omp single
  threads = omp_get_num_threads();
  printf("cast to a pointer: %d\n", threads);

#pragma omp parallel num_threads(sizeof(struct size) / sizeof(int) + 1)
#pragma omp single
  threads = omp_get_num_threads();
  printf("size of a type: %d\n", threads);

#pragma omp parallel num_threads(sizeof(array) / sizeof(array[0]))
#pragma omp single
  threads = omp_get_num_threads();
  printf("size of an array: %d\n", threads);

#pragma omp parallel num_threads((unsigned int)n) if ('a' < 'b' && pointer)
#pragma omp single
  threads = omp_get_num_threads();
  printf("cast: %d\n", threads);

#pragma omp parallel num_threads(MAX(n, TWO))
#pragma omp single
  threads = omp_get_num_threads();
  printf("macros: %d\n", threads);

#pragma omp parallel num_threads(next())
#pragma omp single
  threads = omp_get_num_threads();
  printf("call: %d %d\n", threads, calls);

  if (n)
#pragma omp parallel num_threads(n > 2 ? 2 : 1)
  {
#pragma omp single
    threads = omp_get_num_threads();
  }
  printf("body of an if statement: %d\n", threads);

  _Pragma("omp parallel num_threads(pointer->count)")
#pragma omp single
      threads = omp_get_num_threads();
  printf("operator: %d\n", threads);

#pragma omp parallel for schedule(dynamic, (word)n) reduction(+ : sum)         \
    num_threads((n, TWO))
  for (int i = 0; i < 20; ++i)
    sum += i;
#pragma omp parallel for collapse(1 + 1) reduction(+ : sum)
  for (int i = 0; i < 20; ++i)
    for (int j = 0; j < 3; ++j)
      sum += i;
  printf("loops: %d\n", sum);
  return 0;
}
