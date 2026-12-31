// The body of "begin metadirective" ends at "end metadirective".
#include <stdio.h>

static int total;

static void add(int *values, int count) {
#pragma omp begin metadirective                                                \
    when(implementation = {vendor(llvm)} : parallel num_threads(2))            \
    default(single)
  // Two statements
#pragma omp critical
  total += 1;
#pragma omp for
  for (int i = 0; i < count; ++i)
    values[i] += i;
#pragma omp end metadirective
#pragma omp begin metadirective when(user = {condition(0)} : parallel for)     \
    default(for)
  for (int i = 0; i < count; ++i)
    values[i] += 1;
#pragma omp end metadirective
}

int main(void) {
  int values[4] = {0};
  add(values, 4);
  {
#pragma omp begin metadirective when(user = {condition(0)} : parallel)
    {
      int values = 7;
      total += values; // inner
    }
#pragma omp end metadirective
  }
  printf("%d %d\n", values[3], total);
}
