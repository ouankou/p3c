// Functions that declare other functions in their bodies
#include <stdio.h>

static int failures = 0;

static void check(int number, int value, int expected) {
  if (value != expected) {
    printf("%d: %d instead of %d\n", number, value, expected);
    ++failures;
  }
}

static int unused(int value) {
  int missing(int);
  return value + 1;
}
static int later(int value) {
  int twice(int), one = 1;
  return twice(value) + one;
}
static int nested(int value) {
  int twice(int);
  {
    int twice(int), thrice(int = 2);
    value = twice(value) + thrice();
  }
  return later(value);
}
template <class T> static T instance(T value) {
  extern T thrice(T);
  return thrice(value);
}
struct Member {
  int factor;
  int apply(int value) const {
    int thrice(int);
    return thrice(value) * factor;
  }
};

// These calls stay: the same declaration in main means another function.
namespace other {
static int later(int value) {
  int twice(int);
  return twice(value);
}
int twice(int value) { return value * 20; }
int inside(int value) {
  int result = later(value);
  return result;
}
} // namespace other

int main() {
  int a = unused(3);
  check(1, a, 4);
  a = later(5);
  check(2, a, 11);
  a = later(a) + later(1);
  check(3, a, 26);
  a = nested(2);
  check(4, a, 21);
  a = instance(4);
  check(5, a, 12);
  Member member = {2};
  a = member.apply(3);
  check(6, a, 18);
  a = other::later(2);
  check(7, a, 40);
  a = other::inside(3);
  check(8, a, 60);
  return failures;
}

int twice(int value) { return value * 2; }
int thrice(int value) { return value * 3; }
