#include <stdio.h>

// The lowered code has pointers to shared variables.  `typeof(x)` still means
// the type of the variable there.
int main(void) {
  int x = 1, sum = 0;
  double values[3] = {1, 2, 3};
  int counted[] = {7, 8, 9};
  char text[] = "four";
  __typeof__(x) y = 4, z = 5;
#pragma omp parallel num_threads(1) shared(x, y, values, sum) firstprivate(z)
  {
    __typeof__(x) copy = x;
    copy += 5;
    __typeof__(values) others = {4, 5, 6};
    __typeof__(&x) pointer = &copy;
    *pointer += 1;
    __typeof__(values[0]) *element = &others[1];
    __typeof__(y) number = y;
    number += z;
    z += 1;
    sum = copy + number + (int)*element + (int)sizeof(__typeof__(x + 1L));
  }
  printf("%d %d %d %d %g\n", x, y, z, sum, values[1]);
#pragma omp parallel num_threads(1) shared(sum)
  {
    __typeof__(counted) same;
    __typeof__(text) *all = &text;
    same[2] = (int)sizeof(same) / (int)sizeof(int);
    sum = 10 * same[2] + (int)sizeof(*all);
  }
  printf("%d\n", sum);
  sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (__typeof__(x) i = 0; i < 10; ++i) {
    __typeof__(sum) part = i;
    sum += part;
  }
  printf("%d\n", sum);
  return 0;
}
