#include <omp.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
  int misplaced = 0, sum = 0;
#pragma omp parallel num_threads(4) reduction(+ : misplaced, sum)
  {
    char tag;
    double row[3], other;
#pragma omp allocate(row, other) align(128)
#pragma omp allocate(tag) allocator(omp_default_mem_alloc)
    tag = 1;
    row[2] = other = omp_get_thread_num();
    misplaced += (uintptr_t)row % 128 != 0 || (uintptr_t)&other % 128 != 0;
    sum += row[2] + other + tag;
  }
  printf("%d %d\n", misplaced, sum);
  return 0;
}
