// An inlined function runs in front of the statement with its call. So what
// C++17 evaluates ahead of the call has to run in front of it, too.
#include <initializer_list>
#include <stdio.h>
#include <typeinfo>

static int order = 0, failures = 0, x = 1, values[10];

static int next(int value) {
  order = order * 10 + value;
  return value + x;
}
static void add(int value) { x += value; }
static int calls() {
  static int number = 0;
  return ++number;
}
constexpr int twice(int value) { return value * 2; }

struct pair {
  int a, b;
};
struct line {
  pair from;
  int to[2];
};
struct reference {
  const int &a;
  int b;
};
struct extended : reference {
  int c, &d;
};
struct recursive {
  static recursive none;
  int a, b;
};
recursive recursive::none;
struct maker {
  int a;
  maker(int first) : a(first) {}
  int sum(int value) const { return a * 10 + value; }
};
struct stream {
  int total = 0;
  maker inner{5};
  maker *operator->() {
    order = order * 10 + 9;
    return &inner;
  }
  int &operator[](int index) { return values[index]; }
};
stream &operator<<(stream &out, int value) {
  out.total = out.total * 10 + value;
  return out;
}

// The order that these functions see
extern int (*const from_outside)(int);
static int first(int value) { return from_outside(value); }
static maker make(int value) { return maker(from_outside(value)); }

static void check(int number, int expected_order, int value, int expected) {
  if (order != expected_order || value != expected) {
    printf("%d: order %d instead of %d, value %d instead of %d\n", number,
           order, expected_order, value, expected);
    ++failures;
  }
  order = 0;
  x = 1;
}

int main() {
  int n = 3, z = 0;

  // Operators that evaluate their left operand first
  z = (x = 2, next(1));
  check(1, 1, z, 3);
  z = (x++, next(1)) + (n > 2 ? next(2) : 0);
  check(2, 12, z, 7);
  z = first(1) << next(2);
  check(3, 12, z, 8);
  z = (values + first(3))[next(1)] + 4;
  check(4, 31, z, 4);
  z = n < 2 && (x = 5, next(1)) > 2;
  check(5, 0, z, 0);
  z = n > 2 || next(1) > 2;
  check(6, 0, z, 1);
  z = x << (n > 2 ? next(1) : next(2));
  check(7, 1, z, 4);
  n > 2 ? add(4) : add(5);
  check(8, 0, x, 5);
  x = 3, add(x);
  check(9, 0, x, 6);

  // Assignments evaluate the right operand first.
  values[next(1)] = first(4);
  check(10, 41, values[2], 4);
  values[first(2)] += next(5);
  check(11, 52, values[2], 10);
  int *cursor = values;
  *cursor++ = next(x = 4);
  check(12, 4, values[0] + int(cursor - values), 9);

  // Braces, unlike other lists of arguments
  pair both = {first(1), next(2)};
  check(13, 12, both.a * 10 + both.b, 13);
  line nested = {{x, next(x = 3)}, {x, next(x = 6)}};
  check(14, 36,
        nested.from.a * 1000 + nested.from.b * 100 + nested.to[0] * 10 +
            nested.to[1],
        1000 + 600 + 30 + 12);
  int row[] = {x++, next(x), x++, next(x)};
  check(15, 23, row[0] * 1000 + row[1] * 100 + row[2] * 10 + row[3], 1426);
  reference stays = {first(1), next(2)};
  check(16, 12, stays.b, 3);
  int listed = 0;
  for (int element : {first(1), next(2)})
    listed = listed * 10 + element;
  check(17, 12, listed, 13);

  // Overloaded operators have the order of the built-in ones.
  stream out;
  out << next(1) << next(2);
  check(18, 12, out.total, 23);
  out[next(1)] = next(2);
  check(19, 21, values[2], 3);
  z = out->sum(next(1));
  check(20, 91, z, 52);
  z = make(3).sum(next(1));
  check(21, 31, z, 32);

  // Conditions and steps of loops
  int i = 0;
  while (first(i++) << next(i) < 9)
    ++z;
  check(22, 11223, z, 34);
  z = 0;
  do
    ++z;
  while (first(z) << next(1) < 12);
  check(23, 112131, z, 3);
  for (i = 0; i < 3; add(i), ++i)
    z += i;
  check(24, 0, z * 10 + x, 64);
  switch (first(1) << next(1)) {
  case 4:
    z = 5;
  }
  check(25, 11, z, 5);

  // These calls are never evaluated, evaluated once or needed by the compiler.
  z = sizeof(next(1)) + sizeof(typeid(next(2))) * 0 + noexcept(next(3));
  check(26, 0, z, sizeof(int));
  z = 0;
  for (i = 0; i < 3; ++i) {
    static int kept = next(4);
    z += kept++;
  }
  check(27, 4, z, 18);
  z = calls() * 10;
  z += calls();
  check(28, 0, z, 12);
  const int bound = twice(4);
  constexpr int size = twice(3);
  int array[bound];
  z = sizeof(array) / sizeof(int) + size;
  static_assert(twice(2) == 4);
  check(29, 0, z, 14);

  recursive own = {first(1), next(2)};
  check(30, 12, own.a * 10 + own.b, 13);
  extended several = {{first(1), next(2)}, next(3), x};
  check(31, 123, several.b * 100 + several.c * 10 + several.d, 341);
  reference stored[] = {{first(1), 2}, {first(3), next(4)}};
  check(32, 134, stored[1].b, 5);
  return failures;
}

static int show(int value) {
  order = order * 10 + value;
  return value;
}
int (*const from_outside)(int) = show;
