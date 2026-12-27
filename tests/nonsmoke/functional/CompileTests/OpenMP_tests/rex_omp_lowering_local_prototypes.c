// Regions that use functions which only a prototype in a block declares
#include <stdio.h>

int defined_before(void) { return 1; }

static int around_the_region(void) {
  extern int defined_before(void);
  int defined_after(int);
  int result = 0;
  {
    extern int never_used(void), first_of_group(void), second_of_group(int);
#pragma omp parallel num_threads(2) reduction(+ : result)
    result += defined_before() + defined_after(2) + first_of_group() +
              second_of_group(3);
  }
  return result;
}

static int in_the_region(void) {
  int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  {
    extern int only_in_region(void);
    result += only_in_region();
#pragma omp critical
    {
      extern int only_in_region(void);
      int defined_after(int);
      result += only_in_region() + defined_after(1);
    }
  }
  return result;
}

static int in_a_called_function(void) {
  extern int defined_before(void);
  return defined_before();
}

static int called(void) {
  int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  result += in_a_called_function() + defined_before();
  return result;
}

int main(void) {
  printf("%d %d %d\n", around_the_region(), in_the_region(), called());
  return 0;
}

int never_used(void) { return 0; }
int defined_after(int x) { return 10 * x; }
int first_of_group(void) { return 100; }
int second_of_group(int x) { return 1000 * x; }
int only_in_region(void) { return 10000; }
