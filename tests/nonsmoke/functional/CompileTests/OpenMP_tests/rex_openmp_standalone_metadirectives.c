// Metadirectives whose variants all stand alone don't own the statement behind
// them.
#include <stdio.h>

static int run(int n) {
  int total = 0;
#pragma omp parallel num_threads(2)
  {
#pragma omp atomic
    total += n;
    // The last thing in a block
#pragma omp metadirective when(user = {condition(n > 5)} : barrier)            \
    otherwise(taskwait)
  }
  // In front of a declaration that the rest of the block uses
#pragma omp metadirective when(user = {condition(n > 5)} : taskyield)
  int k = 3;
#pragma omp metadirective when(device = {kind(nohost)} : barrier)
#pragma omp parallel num_threads(3) reduction(+ : k)
  k += n;
  if (n > 5)
#pragma omp metadirective otherwise(nothing)
    k += 100;
#pragma omp metadirective when(user = {condition(n > 5)} :)
  return total + k;
#pragma omp metadirective when(user = {condition(n > 5)} : flush)
}

int main(void) {
  printf("%d %d\n", run(6), run(1));
  return 0;
}
