// A task can run after the function that created it, or the task around it, has
// returned.  It must not keep the address of anything that was local there.
#include <omp.h>
#include <stdio.h>
#include <string.h>

static void overwrite_stack(void) {
  volatile char bytes[4096];
  memset((char *)bytes, 0x5a, sizeof bytes);
}

int main(void) {
  int sum = 0, count = 0;
#pragma omp parallel num_threads(4) shared(sum, count)
#pragma omp single
  {
#pragma omp taskgroup
    for (int i = 0; i < 200; i++) {
#pragma omp task shared(sum, count) firstprivate(i)
      {
#pragma omp task shared(sum, count)
        {
          overwrite_stack();
#pragma omp task shared(sum)
#pragma omp atomic
          sum += i;
#pragma omp atomic
          count += 1;
        }
      }
      overwrite_stack();
    }
  }
  printf("%d %d\n", sum, count);
  return 0;
}
