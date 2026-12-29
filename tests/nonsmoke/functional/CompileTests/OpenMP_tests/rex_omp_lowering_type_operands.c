// A type with the prototype of a function belongs to the expression whose
// operand it is, and moves with it to the outlined function.
#include <stdio.h>

static int add(int a, int b) { return a + b; }

typedef int vector __attribute__((vector_size(4 * sizeof(int))));
typedef const int pair[2];

int main(void) {
  int sum = 0;
  const vector steps = {1, 2, 3, 4};
  pair table[2] = {{1, 2}, {3, 4}};
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < 100; ++i) {
    __typeof__(int (*)(int, int)) function = add;
    sum += function(i, sizeof(int (*)(int, int)) == sizeof(void *));
    sum += __alignof__(int (*)(int)) == __alignof__(void *);
    sum += ((int (*)(int, int))function)(1, 2);
    sum += sizeof(__typeof__(int (*)(int[2], char *))) == sizeof(void *);
    sum += *(int[]){sizeof(int (*[3])(void)) / sizeof(void *)};
    __typeof_unqual__(steps) next = steps + steps;
    next[1]++;
    sum += next[i % 4];
    __typeof_unqual__(table) cells = {{0, 0}, {0, 0}};
    __typeof_unqual__(pair) last = {5, 6};
    cells[i % 2][1] = table[i % 2][1];
    last[1]++;
    sum += cells[i % 2][1] + last[1];
  }
  printf("%d\n", sum);
  return 0;
}
