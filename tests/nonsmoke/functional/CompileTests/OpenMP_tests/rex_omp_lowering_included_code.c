/* Regions have code from other files, and other files have regions. */
#include <stdio.h>

static int shared_count;

static int inside(int limit) {
  int total = 0;
#pragma omp parallel num_threads(3) reduction(+ : total)
  {
    total += 1;
#define OP +
#include "rex_omp_lowering_included_sum.inc"
#undef OP
#define OP -
#include "rex_omp_lowering_included_sum.inc"
#undef OP
    total += 2;
  }
#ifdef SUM_START
  total += 100 * SUM_START;
#endif
  return total;
}

static int lists(void) {
  static const int numbers[] = {
#include "rex_omp_lowering_included_list.inc"
  };
  int total = 0;
#pragma omp parallel for reduction(+ : total)
  for (int i = 0; i < 3; ++i) {
    const int more[] = {
#include "rex_omp_lowering_included_list.inc"
        , 4};
    total += numbers[i] * more[i + 1];
  }
  return total;
}

static int regions(int limit) {
  int total = 0;
  if (limit > 3) {
#include "rex_omp_lowering_included_region.inc"
  }
#include "rex_omp_lowering_included_region.inc"
  return total;
}

/* The directives of the other file belong to a region of this file. */
static int nested(int limit) {
  int total = 0;
#pragma omp parallel num_threads(1) reduction(+ : total)
  {
#include "rex_omp_lowering_included_region.inc"
  }
  return total;
}

static int types(int n) {
  int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
#include "rex_omp_lowering_included_types.inc"
    struct Own {
      int first;
#include "rex_omp_lowering_included_members.inc"
    } own = {n, 2, green};
    enum Name {
#include "rex_omp_lowering_included_names.inc"
      three
    } name = three;
    Holder holder = {{own.first, own.b}};
    total += holder.pair.a * holder.pair.b * TYPES_FACTOR + name + two;
  }
  return total;
}

/* The statements of a conditional are changed, the next one isn't. */
static int conditionals(int limit) {
  int total = 0;
#define STEP 3
#ifdef __STDC__
  total += STEP;
#else
  total = 1;
#endif
  total *= 2;
#ifdef STEP
  total += 1;
#else
  total -= 1;
#endif
  total += STEP;
#undef STEP
#define STEP 5
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
#define OP +
#include "rex_omp_lowering_included_sum.inc"
#undef OP
    total += STEP;
  }
#undef STEP
  return total;
}

int main(void) {
  printf("%d %d %d\n", inside(5), lists(), types(3));
  const int first = regions(4);
  const int second = nested(4);
  printf("%d %d %d\n", first, second, shared_count);
  printf("%d\n", conditionals(4));
  return 0;
}
