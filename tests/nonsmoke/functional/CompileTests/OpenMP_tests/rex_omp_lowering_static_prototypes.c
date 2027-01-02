/* The outlined functions are in a file of their own, which needs the
   definitions of the static functions. Only the first declaration of a function
   has to have the keyword. */
#include <stdio.h>

static int plain(int n);
static inline int inlined(int n);
static int counter(void);
static int last(int n);
static int factor = 2;

int plain(int n) { return n * factor; }
inline int inlined(int n) { return n + factor; }
int counter(void) {
  static int calls = 0;
  return ++calls;
}

int main(void) {
  int sum = 0;
#pragma omp parallel for reduction(+ : sum) num_threads(2)
  for (int i = 0; i < 10; ++i)
    sum += plain(i) + inlined(i) + last(i);
  printf("%d\n", sum);

  factor = 3;
#pragma omp parallel num_threads(1)
  sum = counter() + plain(1);
  printf("%d %d %d\n", sum, counter(), last(1));
  return 0;
}

int last(int n) { return plain(n) + 1; }
