// The cleanup after inlining replaces a variable by its constant value. It must
// keep the variables that a reference refers to.
#include <stdio.h>

static int one() { return 1; }

struct reference {
  int &to;
};
struct extended : reference {
  int size;
};
struct constants {
  struct {
    const int &to;
  } list[2];
  static constants none;
};

static int &counter() {
  static int count = 3;
  one();
  return count;
}
static void increase(int &number) { ++number; }

static int failures = 0;

static void check(int number, int value, int expected) {
  if (value != expected) {
    printf("%d: %d instead of %d\n", number, value, expected);
    ++failures;
  }
}

int main() {
  int a = 3;
  reference member = {a};
  member.to = 5;
  check(one(), a, 5);
  int b = 3;
  extended inherited = {{b}, one()};
  inherited.to = 6;
  check(2, b, 6);
  int c = 3;
  reference designated = {.to = c};
  designated.to = 7;
  check(3, c, 7);
  int d = 3;
  constants both = {{{d}, {d}}};
  check(4, &both.list[0].to == &both.list[1].to, one());

  int e = 3, f = 4;
  int &chosen = one() ? e : f;
  chosen = 8;
  check(5, e * 10 + f, 84);
  int g = 3, h = 4;
  (one() ? g : h) = 9;
  check(6, g * 10 + h, 94);
  int i = 3, k = 4;
  int *pointer = &(one() ? i : k);
  *pointer = 5;
  check(7, i * 10 + k, 54);
  int l = 3, m = 4;
  increase(one() ? l : m);
  check(8, l * 10 + m, 44);
  int n = 3;
  (one(), n) = 6;
  check(9, n, 6);

  ++counter();
  check(10, counter(), 4);
  return failures;
}
