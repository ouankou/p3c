// Enumerators and structures of omp.h without the typedefs that define them
#include <omp.h>
#include <stdio.h>

int main(void) {
  struct omp_lock_t lock;
  int sum = 0, kind = 0, bind = -1;
  omp_init_lock(&lock);
#pragma omp parallel num_threads(4) shared(lock) firstprivate(kind)
  {
    enum omp_sync_hint_t hint = omp_sync_hint_contended;
    kind += omp_sched_dynamic + hint;
    omp_set_lock(&lock);
    sum += kind;
    omp_unset_lock(&lock);
#pragma omp single
    bind = omp_proc_bind_close;
  }
  omp_destroy_lock(&lock);
  printf("%d %d %d\n", sum, kind, bind);
#pragma omp parallel num_threads(2) private(kind)                              \
    allocate(omp_default_mem_alloc : kind)
  {
    kind = omp_get_thread_num();
#pragma omp atomic
    sum += kind;
  }
  printf("%d\n", sum);
  return 0;
}
