// Calls behind labels, and labels that nothing jumps to
#include <stdio.h>

static int x = 1, failures = 0;

static int next(int value) { return value + x; }
// Functions with computed jumps stay.
static int jump(int value) {
  void *targets[] = {&&even, &&odd};
  goto *targets[value & 1];
even:
  value += 10;
odd:
  return value;
}
static void check(int number, int value, int expected) {
  if (value != expected) {
    printf("%d: %d instead of %d\n", number, value, expected);
    ++failures;
  }
}

int main() {
  int n = 3, z = 0;
  // The inliner removes the label, but not the statement.
unused:
  z += 4;
  check(1, z, 4);
  goto directly;
directly:
  z += next(1);
  check(2, z, 6);
outer:
inner:
  z *= 2;
  check(3, z, 12);

  // A jump runs the inlined function again.
  z = 1;
again:
  z = next(next(z));
  if (z < 9)
    goto again;
  check(4, z, 9);
  if (n > 2)
  twice:
    z = next(z);
  if (z < 12)
    goto twice;
  check(5, z, 12);

  // In C++, a jump can't pass new variables.
  if (n > 5)
    goto end;
  z = next(next(n));
end:
  check(6, z, 5);

  void *targets[] = {&&one, &&two};
  z = 0;
  goto *targets[n & 1];
one:
  z = next(next(n));
two:
  z += next(6);
  check(7, z, 7);
  z = jump(1) + jump(2);
  check(8, z, 13);

  // The labels of a switch are targets of jumps, too.
  int list[4] = {};
  switch (n) {
  case 3:
    --n;
    list[next(0)] = jump(n);
  case 1:
    list[next(1)] = jump(3);
    break;
  default:
    n = 0;
    list[next(2)] = jump(4);
  }
  check(9, list[1] * 10 + list[2], 123);
  return failures;
}
