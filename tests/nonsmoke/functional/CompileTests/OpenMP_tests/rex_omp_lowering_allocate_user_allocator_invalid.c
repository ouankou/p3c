#include <omp.h>

int run(omp_allocator_handle_t allocator) {
  int value;
#pragma omp allocate(value) allocator(allocator)
  value = 1;
  return value;
}
