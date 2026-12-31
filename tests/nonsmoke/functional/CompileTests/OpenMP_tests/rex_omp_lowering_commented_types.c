// Local types with comments and directives in front of them. The types leave
// their functions, because outlined code uses them.
#include <stdio.h>

static int arrays(int n) {
  // The first statement
  typedef int row[4];
  /* and the next one */
  typedef row matrix[2];
  matrix values;
  int sum = 0;
#pragma omp parallel for private(values) reduction(+ : sum)
  for (int i = 0; i < n; ++i) {
    values[1][3] = i;
    sum += values[1][3] + (int)(sizeof(values) / sizeof(int));
  }
  return sum;
}

static int records(int n) {
#define FACTOR 3
  struct point {
    // Inside of the type
    int x, y;
  };
#undef FACTOR
#define FACTOR 2
  // In front of a type with its variable
  struct pair {
    struct point first, second;
  } pair = {{1, 2}, {3, 4}};
  int sum = 0;
#pragma omp parallel for firstprivate(pair) reduction(+ : sum)
  for (int i = 0; i < n; ++i) {
    struct point *point = i % 2 == 0 ? &pair.first : &pair.second;
    sum += point->x * 10 + point->y;
  }
  return sum * FACTOR;
}

static int blocks(int n) {
  int sum = 0;
  if (n > 0) {
    // The first statement of a block
    enum color { RED = 5, GREEN };
    enum color color = GREEN;
#pragma omp parallel for firstprivate(color) reduction(+ : sum)
    for (int i = 0; i < n; ++i)
      sum += color == GREEN ? GREEN : RED;
  } else {
#ifndef COLORS
#define COLORS 1
#endif
    typedef union {
      int number;
      char bytes[4];
    } mixed;
    // The last comment
    mixed value;
    value.number = COLORS;
#pragma omp parallel firstprivate(value) reduction(+ : sum) num_threads(2)
    sum += value.number;
  }
  return sum;
}

int main(void) {
  printf("%d %d %d %d\n", arrays(5), records(4), blocks(3), blocks(0) > 0);
  return 0;
}
