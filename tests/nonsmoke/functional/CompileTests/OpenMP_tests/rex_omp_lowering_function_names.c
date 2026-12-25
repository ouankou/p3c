// __func__ in a region names the function that contains the region, not the
// function that lowering makes from it.
#include <omp.h>
#include <stdio.h>
#include <string.h>

static int same(const char *a, const char *b) { return strcmp(a, b) == 0; }

int main(void) {
  int wrong = 0;
  const char *outside = __func__;
#pragma omp parallel num_threads(2) shared(wrong, outside)
  {
#pragma omp critical
    {
      wrong += !same(__func__, "main") + !same(__func__, outside);
      wrong += !same(__PRETTY_FUNCTION__, "int main(void)");
      wrong += sizeof __func__ != sizeof "main";
    }
#pragma omp single
#pragma omp task
    printf("%s %s\n", __FUNCTION__, __PRETTY_FUNCTION__);
  }
  // Nothing is captured here.
#pragma omp parallel num_threads(1)
  puts(__func__);
  printf("%d\n", wrong);
  return 0;
}
