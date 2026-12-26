// Tiled and unrolled loops, alone and below other loop directives.
#include <stddef.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int hits[24][24];

static int hit(int i, int j) {
  int order;
#pragma omp atomic capture
  order = ++hits[i][j];
  return order * (i * 100 + j);
}

static void show(const char *name) {
  int count = 0, repeated = 0;
  long sum = 0;
  for (int i = 0; i < 24; i++)
    for (int j = 0; j < 24; j++) {
      count += hits[i][j];
      repeated += hits[i][j] > 1;
      sum += (long)hits[i][j] * (i * 31 + j);
      hits[i][j] = 0;
    }
  printf("%s %d %d %ld\n", name, count, repeated, sum);
}

// A tiled nest visits the iterations tile by tile.
static void order(int n, int m, int step) {
#pragma omp tile sizes(2, 3)
  for (int i = 0; i < n; i++)
    for (int j = m; j > 0; j -= step)
      printf(" %d,%d", i, j);
  printf("\n");
#pragma omp tile sizes(4)
#pragma omp tile sizes(2, 2)
  for (int i = n; i >= 1; --i)
    for (int j = 0; j != m; j++)
      printf(" %d,%d", i, j);
  printf("\n");
#pragma omp unroll partial(4)
  for (int i = 0; i < n; i++)
    printf(" %d", i);
  printf("\n");
  // Loops without iterations set their indices.
  int i = -1, j = -1;
#pragma omp tile sizes(2, 2)
  for (i = n; i < n; i++)
    for (j = m; j < m; j++)
      printf(" %d,%d", i, j);
  printf(" ends %d,%d\n", i, j);
  // The inner loop is not one of the nest.
#pragma omp tile sizes(2)
  for (int i = 0; i < 3; i++)
    for (unsigned char j = 255; j != 1; ++j)
      printf(" %d,%d", i, j);
  printf("\n");
}

static void worksharing(int n, unsigned m, int step) {
  long sum = 0;
#pragma omp parallel for num_threads(3) reduction(+ : sum)
#pragma omp tile sizes(3)
  for (int i = 0; i < n; i += step)
    sum += hit(i, 1);
  printf("sum %ld\n", sum);
  show("combined");
#pragma omp parallel num_threads(3)
  {
#pragma omp for collapse(2) schedule(dynamic, 2)
#pragma omp tile sizes(3, 5)
    for (int i = 0; i < n; i += step)
      for (unsigned j = 0; j < m; j++)
        hit(i, j);
  }
  show("collapsed");
#pragma omp parallel for num_threads(3)
#pragma omp unroll partial(3)
  for (size_t i = n; i > 0; i--)
    hit(i, 2);
  show("unrolled");
}

static void nested(int n, int m) {
#pragma omp parallel for num_threads(3)
  for (int i = 0; i < n; i++) {
#pragma omp tile sizes(4)
    for (int j = i; j < m; j++)
      hit(i, j);
#pragma omp unroll partial(2)
    for (int j = 0; j < i; j++) {
#pragma omp critical
      hits[i][j] += 2;
    }
  }
  show("nested");
  if (n > 1)
#pragma omp tile sizes(2)
    for (int i = 0; i < n; i++)
      hit(i, 0);
  else
    hit(0, 0);
  show("substatement");
}

// The number of iterations doesn't fit in the type of the bound.
static void inclusive(unsigned last, int stride) {
#pragma omp tile sizes(4)
  for (long long i = 0; i <= last; i += stride)
    if (i == 6) {
      printf("inclusive %lld\n", i);
      exit(0);
    }
  printf("no iterations\n");
}

// More iterations than a signed type can count.
static void largest(void) {
#pragma omp tile sizes(3)
  for (unsigned long long i = 0; i < ULLONG_MAX; ++i)
    if (i == 5) {
      printf("largest %llu\n", i);
      inclusive(UINT_MAX, 1);
    }
  printf("no iterations\n");
}

// A size that a signed type can't hold. Native Clang does not end this loop.
static void large_tile(int n) {
#pragma omp tile sizes(9223372036854775808ULL)
  for (int i = 0; i < n; i++) {
    printf("large tile %d\n", i);
    if (i == n - 1)
      largest();
  }
  printf("no iterations\n");
}

// The index wraps around in the increment after the last iteration.
static void wrapping(size_t first, unsigned char last, int step) {
#pragma omp tile sizes(2)
  for (size_t i = first; i > 0; i -= step)
    printf(" %zu", i);
#pragma omp tile sizes(2)
  for (unsigned char i = last - 5; i <= last; i += step)
    printf(" %d", i);
  printf("\n");
}

int main(void) {
  order(5, 7, 2);
  order(0, 3, 1);
  worksharing(17, 11, 2);
  worksharing(1, 1, 1);
  nested(6, 13);
  wrapping(10, UCHAR_MAX - 1, 3);
  large_tile(3);
  return 0;
}
