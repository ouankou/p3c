// Declarations of several variables in the code that the lowering moves to
// another file. They use no variable from outside, so the lowering has nothing
// to change in them.
#include <stdio.h>

struct point {
  int x, y;
};
typedef int row[2];

int main(void) {
  int sums[4] = {0}, products[4] = {0}, results[4] = {0};
#pragma omp parallel for
  for (int i = 0; i < 4; i++) {
    int sum = 0, product = 1;
    for (int k = 1; k <= i + 1; k++) {
      int twice, next;
      twice = 2 * k, next = k + 1;
      sum += twice;
      product *= next;
    }
    sums[i] = sum;
    products[i] = product;
  }
#pragma omp parallel num_threads(4)
  {
    int before = 3, after = 4;
#pragma omp for
    for (int i = 0; i < 4; i++) {
      struct point first = {1, 2}, *last = &first, both[2] = {{3, 4}, {5, 6}};
      row numbers = {8, 9}, *address = &numbers;
      static const int one = 1, two = 2;
      results[i] = last->x + first.y + both[1].x + (*address)[1] + one + two +
                   before + after + i;
    }
  }
#pragma omp parallel
#pragma omp single
#pragma omp task shared(results)
  {
    int a = 10, b = 20;
    results[0] += a + b;
  }
  for (int i = 0; i < 4; i++)
    printf("%d %d %d\n", sums[i], products[i], results[i]);
  return 0;
}
