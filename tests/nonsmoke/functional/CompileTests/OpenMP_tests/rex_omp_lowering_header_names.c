/* Only directives use these functions, types and variables of headers. */
#include <math.h>
#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static int functions(int n, double x) {
  int threads = 0;
#pragma omp parallel num_threads(abs(n)) if (fabs(x) > 0.5)
#pragma omp single
  threads = omp_get_num_threads();
  return threads;
}

static int types(int n) {
  int threads = 0;
#pragma omp parallel num_threads((uint8_t)n) if ((size_t)n > 2)
#pragma omp single
  threads += omp_get_num_threads();
#pragma omp parallel num_threads(sizeof(div_t) / sizeof(int))
#pragma omp single
  threads += 10 * omp_get_num_threads();
#pragma omp parallel num_threads(3) if (sizeof(struct tm) > 4 * sizeof(int))
#pragma omp single
  threads += 100 * omp_get_num_threads();
  return threads;
}

static int variables(void) {
  int threads = 0;
#pragma omp parallel num_threads(2) if (stdin != 0)
#pragma omp single
  threads = omp_get_num_threads();
  return threads;
}

/* A local variable hides the function of the header. */
static int hidden(int n) {
  int labs = n, sum = 0;
#pragma omp parallel for num_threads(labs) firstprivate(labs) reduction(+ : sum)
  for (int i = 0; i < 4; ++i)
    sum += labs;
  return sum;
}

int main(void) {
  omp_set_dynamic(0);
  printf("%d %d\n", functions(-3, -0.75), functions(-3, 0.25));
  printf("%d %d %d\n", types(256 + 4), variables(), hidden(2));
  return 0;
}
