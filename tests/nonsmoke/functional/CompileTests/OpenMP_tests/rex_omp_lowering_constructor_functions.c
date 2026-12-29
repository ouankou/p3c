// Programs run these functions once, also if regions move to another file.
#include <stdio.h>

static int starts, ends;

__attribute__((constructor)) static void start(void) {
  printf("start %d\n", ++starts);
}

static void second(void) __attribute__((__constructor__));
static void second(void) { printf("second %d\n", starts); }

static __attribute__((destructor)) void end(void) {
  printf("end %d %d\n", starts, ++ends);
}

__attribute__((used)) static int count = 40;

int main(void) {
  int sum = 0, result = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += starts + count;
#pragma omp target map(tofrom : result) map(to : starts)
  result = starts + 1;
  printf("%d %d %d\n", sum, result, count);
  return 0;
}
