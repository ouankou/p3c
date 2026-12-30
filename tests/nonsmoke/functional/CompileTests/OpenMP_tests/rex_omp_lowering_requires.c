#include <omp.h>
#include <stdio.h>

// The requirements give the atomic constructs without an order theirs.
#pragma omp requires atomic_default_mem_order(acq_rel) dynamic_allocators
#pragma omp requires reverse_offload, unified_shared_memory

int main(void) {
  int data = 0, ready = 0, last = 0;
#pragma omp parallel sections num_threads(2) shared(data, ready, last)
  {
#pragma omp section
    {
      data = 5;
#pragma omp atomic write
      ready = 1;
    }
#pragma omp section
    {
      int now = 0;
      do {
#pragma omp atomic read
        now = ready;
      } while (!now && omp_get_num_threads() > 1);
#pragma omp atomic capture relaxed
      last = ready += data;
    }
  }
  printf("%d %d %d\n", ready, data, last);
  return 0;
}
