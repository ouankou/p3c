#include <stdio.h>

static int rex_calls;

static int rex_next_size(void) { return ++rex_calls + 1; }

static void rex_consume(int value) { rex_calls += value; }

// Both declarations evaluate rex_next_size() where they are reached, so moving
// either into the block would skip that call when flag is zero.
static int rex_bounds(int flag) {
  int rex_array[rex_next_size()];
  int (*rex_row)[rex_next_size()];
  if (flag) {
    rex_array[0] = 1;
    rex_consume(rex_array[0]);
    rex_row = 0;
    rex_consume(rex_row != 0);
  }
  return rex_calls;
}

int main(void) {
  int skipped = rex_bounds(0);
  int taken = rex_bounds(1);
  printf("%d %d\n", skipped, taken);
  return 0;
}
