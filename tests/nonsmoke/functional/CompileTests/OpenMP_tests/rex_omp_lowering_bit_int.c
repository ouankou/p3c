// _BitInt(N) as the type of loop indices and of variables in clauses
#include <stdio.h>

typedef _BitInt(24) small_t;
typedef unsigned _BitInt(40) wide_t;
typedef _BitInt(100) large_t;

static void loops(void) {
  int direct = 0, named = 0, wide = 0, nested = 0, down = 0;
  small_t last = 0;
#pragma omp parallel for reduction(+ : direct)
  for (_BitInt(24) i = 0; i < 100; i++)
    direct += (int)i;
#pragma omp parallel for reduction(+ : named) lastprivate(last) schedule(guided)
  for (small_t i = -10; i <= 100; i += 3) {
    named += (int)i;
    last = i;
  }
#pragma omp parallel for reduction(+ : wide) schedule(dynamic, 3)
  for (wide_t i = 1099511627000u; i < 1099511627100u; i += 2)
    wide += (int)(i % 7);
#pragma omp parallel for reduction(+ : nested) collapse(2)
  for (small_t i = 0; i < 10; i++)
    for (wide_t j = 0; j < 10; j++)
      nested += (int)i * (int)j;
#pragma omp parallel for reduction(+ : down) schedule(static, 4)
  for (small_t i = 50; i > 0; i -= 7)
    down += (int)i;
  printf("%d %d %d %d %d %d\n", direct, named, (int)last, wide, nested, down);
}

static void clauses(void) {
  small_t x = 5;
  wide_t y = 7, sum = 0;
  large_t z = (large_t)1 << 90;
#pragma omp parallel for firstprivate(x, z) shared(y) reduction(+ : sum)
  for (int i = 0; i < 100; i++)
    sum += (wide_t)(x + y) + (wide_t)(z >> 89);
#pragma omp parallel
#pragma omp single
  {
#pragma omp task firstprivate(x, z) shared(y)
    y += (wide_t)x + (wide_t)(z >> 90);
#pragma omp taskwait
  }
#pragma omp atomic
  y += 2;
  printf("%d %d\n", (int)sum, (int)y);
}

int main(void) {
  loops();
  clauses();
  return 0;
}
