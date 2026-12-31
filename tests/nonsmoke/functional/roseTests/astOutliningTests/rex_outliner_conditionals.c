/* The preprocessor chooses code in regions, also by macros that change. */
#include <stdio.h>
#include <stdlib.h>

#define LEVEL 3

static int outside(void) {
  int x = 0;
#pragma rose_outline
  {
#if LEVEL > 2
    x += 7;
#else
    x += 100;
#endif
  }
  return x;
}

#undef LEVEL
#define LEVEL 1

static int inside(void) {
  int x = 0;
#pragma rose_outline
  {
#define FLAG 1
#if FLAG
    x += 5;
#else
    x += 100;
#endif
#undef FLAG
#ifndef FLAG
    x += 2;
#endif
  }
  return x;
}

static int around(int n) {
  int x = n;
#ifdef LEVEL
#pragma rose_outline
  {
    x += 1;
#if LEVEL == 1 && defined(__STDC__)
    if (x > 3)
#else
    if (x > 100)
#endif
      x *= 2;
  }
#else
  x = 100;
#endif
  return x;
}

int main(void) {
  if (outside() != 7 || inside() != 7 || around(3) != 8 || around(1) != 2) {
    printf("%d %d %d %d\n", outside(), inside(), around(3), around(1));
    abort();
  }
  return 0;
}
