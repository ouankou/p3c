// A type with the prototype of a function belongs to the expression whose
// operand it is, and moves with it to the outlined function.
#include <stdio.h>

static int add(int a, int b) { return a + b; }

int main(void) {
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < 100; ++i) {
    __typeof__(int (*)(int, int)) function = add;
    sum += function(i, sizeof(int (*)(int, int)) == sizeof(void *));
    sum += __alignof__(int (*)(int)) == __alignof__(void *);
    sum += ((int (*)(int, int))function)(1, 2);
    sum += sizeof(__typeof__(int (*)(int[2], char *))) == sizeof(void *);
    sum += *(int[]){sizeof(int (*[3])(void)) / sizeof(void *)};
  }
  printf("%d\n", sum);
  return 0;
}
