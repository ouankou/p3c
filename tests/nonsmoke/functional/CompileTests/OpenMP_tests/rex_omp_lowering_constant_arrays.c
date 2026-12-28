/* Each thread or task gets a copy of a constant array. */
#include <stdio.h>

typedef const int constant;

static const int global[3] = {7, 8, 9};

struct pair {
  int first, second;
};

typedef struct {
  short value;
} unnamed;

static int twice(int value) { return 2 * value; }
static int square(int value) { return value * value; }

static int functions(void) {
  int (*const calls[2])(int) = {twice, square};
  int (*const table[1][2])(int) = {{square, twice}};
  int r = 0;
#pragma omp parallel num_threads(2) firstprivate(calls, table) reduction(+ : r)
  r += calls[0](5) + calls[1](5) + table[0][0](3) + table[0][1](3);
  return r;
}

static int regions(int n) {
  const int numbers[3] = {1, 2, 3};
  const double matrix[2][2] = {{1, 2}, {3, 4}};
  constant named[2] = {5, 6};
  const volatile int changing[2] = {10, 20};
  const struct pair pairs[2] = {{1, 2}, {3, 4}};
  const unnamed values[2] = {{100}, {200}};
  int r = 0;
#pragma omp parallel num_threads(2) firstprivate(numbers, matrix, named)       \
    reduction(+ : r)
  r += numbers[n] + (int)matrix[1][n] + named[1];
#pragma omp parallel for num_threads(2) reduction(+ : r)                       \
    firstprivate(changing, pairs, global, values)
  for (int i = 0; i < 2; ++i)
    r += changing[i] + pairs[i].second + global[i] + values[i].value;
  return r;
}

static int tasks(void) {
  const int numbers[3] = {1, 2, 3};
  int r = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(numbers) shared(r)
  for (int i = 0; i < 3; ++i)
    r = 10 * r + numbers[i];
  return r;
}

int main(void) {
  printf("%d %d %d\n", regions(1), tasks(), functions());
  return 0;
}
