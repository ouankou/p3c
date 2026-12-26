// The bounds of collapsed loops are invariant because the directive says so.
// They can be shared variables, and the body can call functions.
#include <stddef.h>
#include <stdio.h>

static int product(int i, int j) { return i * j; }

static void matrix(int rows, int columns) {
  int values[8][9] = {{0}}, sum = 0;
#pragma omp parallel for collapse(2)
  for (int i = 0; i < rows; i++)
    for (int j = 0; j < columns; j++)
      values[i][j] = product(i + 1, j + 1);
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 9; j++)
      sum += values[i][j];
  printf("matrix %d %d: %d\n", rows, columns, sum);
}

struct Grid {
  int width;
  unsigned height;
};

static void strides(const struct Grid *grid, int step) {
  long count = 0, sum = 0;
#pragma omp parallel for collapse(3) schedule(dynamic, 3)                      \
    reduction(+ : count, sum)
  for (int i = grid->width; i > 0; i -= step)
    for (unsigned j = 1; j <= grid->height; j += step)
      for (size_t k = 5; k != 2; k--) {
        count++;
        sum += i * 100 + j * 10 + k;
      }
  printf("strides %d %u %d: %ld %ld\n", grid->width, grid->height, step, count,
         sum);
}

// The values of the outer index need a wide type.
static void wide(long first, int low, int high) {
  long sum = 0;
  int count = 0;
#pragma omp parallel for collapse(2) reduction(+ : sum, count)
  for (long i = first; i < first + 3; i++)
    for (int j = low; j < high; j += 500000000) {
      count++;
      sum += i - first + j / 500000000;
    }
  printf("wide: %d %ld\n", count, sum);
}

// The nests are small, but their indices don't fit in an `int`, or have a
// stride that makes the arithmetic unsigned.
static void constants(void) {
  long count = 0, sum = 0;
#pragma omp parallel for collapse(2) reduction(+ : count, sum)
  for (int j = 0; j < 3; j++)
    for (long i = 20; i >= -4; i -= 3u) {
      count++;
      sum += i * 10 + j;
    }
#pragma omp parallel for collapse(2) reduction(+ : count, sum)
  for (int j = 0; j < 3; j++)
    for (long long i = -20; i < 6000000000; i += 2000000000) {
      count++;
      sum += i / 10 + j;
    }
  printf("constants: %ld %ld\n", count, sum);
}

static void indices(void) {
  int i, j, last = 0;
#pragma omp parallel for collapse(2) lastprivate(i, j, last)
  for (i = 0; i < 9; i += 2)
    for (j = 5; j > -4; j -= 2)
      last = i * j;
  printf("indices %d %d %d\n", i, j, last);
}

int main(void) {
  matrix(0, 9);
  matrix(8, 0);
  matrix(8, 9);
  matrix(3, 5);
  struct Grid grids[] = {{7, 4}, {7, 0}, {0, 4}, {1, 1}};
  for (int i = 0; i < 4; i++)
    for (int step = 1; step < 4; step++)
      strides(&grids[i], step);
  wide(1L << 40, -1000000000, 1000000000);
  constants();
  indices();
  return 0;
}
