/* The names of macros mean something only in a part of the file. */
#include <stdio.h>
#include <stdlib.h>

#define COUNT 10

static int first(int x) {
  int total = 0;
#pragma rose_outline
  total += COUNT * x;
  return total;
}

#undef COUNT
#define COUNT 20

static int second(int x) {
  int total = 0;
#pragma rose_outline
  total += COUNT * x;
  return total;
}

static int before(int x) {
#define FACTOR 3
#define NESTED (FACTOR + COUNT)
#define RESULT total
  int total = 0;
#pragma rose_outline
  RESULT += FACTOR * x + NESTED;
#undef FACTOR
  return RESULT;
}

static int inside(int x) {
  int total = 0;
#pragma rose_outline
  {
#define FACTOR 5
    total += FACTOR * x;
    if (total > 0) {
#define OFFSET 7
      total += OFFSET;
    }
  }
  total += FACTOR + OFFSET;
  if (total > 0)
#pragma rose_outline
  {
#undef OFFSET
#define OFFSET 1
    total += OFFSET;
  }
#undef FACTOR
  return total + OFFSET;
}

int main(void) {
  if (first(1) != 10 || second(1) != 20 || before(1) != 26 || inside(1) != 26) {
    printf("%d %d %d %d\n", first(1), second(1), before(1), inside(1));
    abort();
  }
  return 0;
}
