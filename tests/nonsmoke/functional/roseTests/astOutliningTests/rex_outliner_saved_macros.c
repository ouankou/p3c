/* A region can save and restore macros, and set the line. */
#include <stdio.h>
#include <stdlib.h>

#define SIZE 10
static int saved(int n) {
  int x = 0;
#pragma push_macro("SIZE")
#pragma rose_outline
  {
    x += SIZE;
#undef SIZE
#define SIZE 100
    x += SIZE;
  }
  x += SIZE;
#pragma pop_macro("SIZE")
  if (n > 1)
#pragma rose_outline
  {
#pragma push_macro("SIZE")
#undef SIZE
#define SIZE 1000
    x += SIZE;
#pragma pop_macro("SIZE")
    x += SIZE;
#define FIRST_LINE 500
#line FIRST_LINE
    x += FIRST_LINE;
#undef FIRST_LINE
  }
  return x + SIZE;
}

static int after(void) { return SIZE; }

int main(void) {
  if (saved(2) != 1730 || after() != 10) {
    printf("%d %d\n", saved(2), after());
    abort();
  }
  return 0;
}
