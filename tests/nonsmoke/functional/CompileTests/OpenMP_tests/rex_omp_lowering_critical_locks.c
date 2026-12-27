// All critical constructs of a program with one name share a lock, also those
// of functions without a region around them.
#include <stdio.h>
#include <unistd.h>

int count, named_count;
void add(void);

static void before_the_definition(void) {
#pragma omp parallel num_threads(4)
  add();
}

static void increment(int *counter) {
  int old = *counter;
  usleep(20);
  *counter = old + 1;
}

void add(void) {
#pragma omp critical
  increment(&count);
#pragma omp critical(name)
  increment(&named_count);
}

int main(void) {
  before_the_definition();
#pragma omp parallel num_threads(4)
  for (int i = 0; i < 100; i++) {
    if (i % 2) {
      add();
    } else {
#pragma omp critical(name)
      increment(&named_count);
#pragma omp critical
      increment(&count);
    }
  }
  printf("%d %d\n", count, named_count);
  return 0;
}
