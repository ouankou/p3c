{
  int local = limit;
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
    int mine = local;
#pragma omp for schedule(dynamic)
    for (int i = 0; i < limit; ++i) {
#define OP +
#include "rex_omp_lowering_included_sum.inc"
#undef OP
    }
    total += mine;
#pragma omp critical
    shared_count++;
  }
}
