/* Types use macros whose names mean something only in a part of the file. */
#include <stdio.h>
#include <string.h>

#define COUNT 4
#define LAST_OF(x) x[COUNT - 1]

static int table[COUNT] = {1, 2, 3, 4};
struct item {
  int values[COUNT];
  unsigned bits : COUNT;
};

static int arrays(void) {
  int a[COUNT], total = 0;
  memset(a, 0, sizeof(a));
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
    int b[COUNT], c[2][COUNT + 1];
    for (int i = 0; i < COUNT; ++i)
      b[i] = i + (int)(sizeof(b) + sizeof(c)) + (int)sizeof(int[COUNT]);
    total += LAST_OF(b);
#pragma omp critical
    LAST_OF(a) += b[0];
  }
  return total + a[COUNT - 1];
}

#undef COUNT
#define COUNT 2

/* The types have the old number, the code has the new one. */
static int structures(void) {
#define LAST (COUNT + 1)
  struct pair {
    int items[LAST];
    unsigned small : LAST;
  } pair = {{1, 2, 3}, 5};
  struct item item = {{1, 2, 3, 4}, 9};
  int total = 0;
#pragma omp parallel for firstprivate(pair, item, table) reduction(+ : total)
  for (int i = 0; i < 6; ++i) {
    __typeof__(pair.items[LAST - 1]) value = pair.items[LAST - 1];
    enum { SCALE = LAST * 2 };
    int copy[LAST] = {value, SCALE, (int)pair.small};
    total += copy[i % LAST] + item.values[COUNT] + (int)item.bits;
    total += table[COUNT];
  }
#undef LAST
  return total;
}

static int statics(void) {
#define LAST 3
  static int numbers[LAST] = {1, 2, 3};
  int total = 0;
#pragma omp parallel for reduction(+ : total) firstprivate(numbers)
  for (int i = 0; i < LAST; ++i) {
    enum { width = LAST * 2 };
    int (*p)[LAST] = &numbers;
    __typeof__(int[LAST]) q = {0};
    total += (*p)[i] * width + (int)(sizeof(q) / sizeof(q[0]));
  }
#undef LAST
#define LAST 10
  return total;
}

static int nested(void) {
  int total = 0, grid[COUNT][LAST];
#pragma omp parallel for reduction(+ : total)
  for (int i = 0; i < COUNT; ++i)
    for (int j = 0; j < LAST; ++j) {
      grid[i][j] = i * LAST + j;
      total += grid[i][j] * (int)(sizeof(grid) / sizeof(grid[0]));
    }
  return total;
}

#undef COUNT
#define COUNT 100

int main(void) {
  printf("%d %d %d\n", arrays(), structures(), COUNT);
  printf("%d %d %zu\n", statics(), nested(), sizeof(struct item));
  return 0;
}
