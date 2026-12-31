// Clauses use macros with parameters and macros of the preprocessor.
#include <omp.h>
#include <stdio.h>

#define THREADS 3
#define TWICE(x) (2 * (x))
#define FUNCTION TWICE
#define ADD(a, b) a + b
#define SUM(first, ...) ((first) + ADD(__VA_ARGS__))
#define SMALLER(a, b) ((a) < (b) ? (a) : (b))
#define NAMES(x, y) x, y
#define JOIN(a, b) a##b
#define CLAUSE(kind, ...) kind(__VA_ARGS__)
#define NOTHING
#define NONE(x)
#define LINE __LINE__
#define factor factor
#define TEXT(...) #__VA_ARGS__
#define PRAGMA(...) _Pragma(TEXT(__VA_ARGS__))
#define PARALLEL(n) PRAGMA(omp parallel num_threads(TWICE(n)) reduction(+ : n1))

int main(void) {
  int n1 = 0, n2 = 0, n3 = 0, n4 = 0, factor = 1, values[8] = {0};
#pragma omp parallel num_threads(TWICE(THREADS)) reduction(+ : n1)
  n1 += 1;
#pragma omp parallel num_threads(FUNCTION(2)) reduction(+ : JOIN(n, 2))
  n2 += 1;
#pragma omp parallel num_threads(SUM(1, 2, THREADS)) CLAUSE(reduction, + : n3) \
    NOTHING NONE(4) firstprivate(factor)
  n3 += factor;
#pragma omp parallel num_threads(LINE) CLAUSE(reduction, + : n4)
  n4 += 1;
  printf("%d %d %d %d\n", n1, n2, n3, n4);

  n1 = 0;
  PARALLEL(1)
  n1 += 1;
#pragma omp parallel for schedule(static, SMALLER(4, TWICE(1))) if (LINE > 5)
  for (int i = 0; i < 8; ++i)
    values[i] = i;
#pragma omp parallel for NOTHING
  for (int i = 0; i < 8; ++i)
    values[i] += i;
#pragma omp parallel for CLAUSE(shared, NAMES(values, n2)) NONE()
  for (int i = 0; i < 8; ++i)
    values[i] += n2;
  printf("%d %d %d\n", n1, values[0], values[7]);

  // Each line of a directive has its own number.
  n1 = n2 = n3 = 0;
#pragma omp parallel for schedule(static, 1) reduction(+ : n1, n2, n3)         \
    num_threads(LINE - 48)
  for (int i = 0; i < 1; ++i)
    n1 = omp_get_num_threads();
#pragma omp parallel for schedule(static, 1)                                   \
    reduction(+ : n1, n2, n3) if (parallel : 1) firstprivate(factor)           \
    shared(values) num_threads(SMALLER(64, __LINE__ - 48))
  for (int i = 0; i < 1; ++i)
    n2 = omp_get_num_threads();
  // clang-format off
#pragma omp parallel for schedule(static, 1) /* A comment can have
    several lines, too. */ num_threads(LINE - 48) reduction(+ : n3)
  // clang-format on
  for (int i = 0; i < 1; ++i)
    n3 = omp_get_num_threads();
  printf("%d %d %d\n", n1, n2, n3);
  return 0;
}
