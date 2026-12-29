// Variables, types and casts with prototypes that are written in a region
#include <stdio.h>
#include <stdlib.h>

static int twice(int value) { return 2 * value; }
static int (*choose(int which))(int) { return which ? twice : abs; }
static int less(const void *a, const void *b) {
  return *(const int *)a - *(const int *)b;
}
static int apply(int (*function)(int), int value) { return function(value); }

int main(void) {
  int sum = 0, base = 3;
#pragma omp parallel num_threads(2) reduction(+ : sum) shared(base)
  {
    int (*single)(int) = twice;
    int (*named)(int value), (*table[2])(int) = {twice, abs};
    int (*(*maker)(int which))(int) = choose;
    int (*caller)(int (*function)(int inner), int value) = apply;
    typedef int function_type(int value);
    typedef int (*pointer_type)(int);
    function_type *from_type = twice;
    pointer_type other = abs;
    void *hidden = (void *)twice;
    int twice(int value);
    named = twice;
    sum += single(base) + named(1) + table[1](-4) + maker(0)(-5);
    sum += caller(single, 2) + from_type(3) + other(-1);
    sum += ((int (*)(int number))hidden)(7);
#pragma omp barrier
#pragma omp single
    {
      int (*in_single)(int) = maker(1);
#pragma omp task shared(sum) firstprivate(in_single)
      {
        int (*in_task)(int) = in_single;
        int values[3] = {3, 1, 2};
        int (*compare)(const void *, const void *) = less;
        qsort(values, 3, sizeof(int), compare);
#pragma omp atomic
        sum += in_task(values[0]) - 2;
      }
    }
  }
#pragma omp parallel for num_threads(2) reduction(+ : sum)
  for (int i = 0; i < 6; ++i) {
    int (*in_loop)(int) = i % 2 ? twice : abs;
    if (i > 2) {
      int (*nested)(int) = in_loop;
      sum += nested(-i);
    }
  }
#pragma omp parallel num_threads(2) reduction(+ : sum)
#pragma omp sections
  {
#pragma omp section
    {
      int (*first)(int) = twice;
      sum += first(10);
    }
#pragma omp section
    {
      int (*second)(int) = abs;
      sum += second(-20);
    }
  }
  printf("%d\n", sum);
  return 0;
}
