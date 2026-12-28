// Comments inside of statements and expressions keep their places.

#include <initializer_list>
#define INCREMENT(value) ((value) + 1)
#define THREE 3
#define MAXIMUM(a, b)                                                          \
  ({                                                                           \
    int first = (a), second = (b);                                             \
    first > second ? first : second;                                           \
  })

struct Pair {
  int first, second;
};

struct Point {
  int x, y;
  Point(int value)
      : /* 1 */ x(/* 2 */ value /* 3 */), /* 4 */ y(/* 5 */ 2 /* 6 */) {}
  Point() : Point(/* 7 */ 3) {}
};

struct Derived : public Point {
  Derived() : Point(4 /* 8 */) {}
};

template <class T> int size = 1 /* 9 */;
template <class T> int size<T *> = 2 /* 10 */;

int add(int a, int b) { return a + b; }
int sum(Pair pair) { return pair.first + pair.second; }

int loops() {
  int i, total = 0, values[3] = {1, 2, 3};
  for (i = 0; // the initializer
       i < 3; // the test
       ++i)   // the increment
    total++;
  for (/* 11 */ int k = 0 /* 12 */; /* 13 */ k < 3 /* 14 */;
       /* 15 */ ++k /* 16 */)
    total++;
  for (;;) {
    if (total++ > 9)
      break;
  }
  while (/* 17 */ total > 3 /* 18 */ && total < 100) // behind the test
    total--;
  do {
    total++;
  } while (/* 19 */ total < 5 /* 20 */);
  for (int value : /* 21 */ values)
    total += value;
  for (int value /* 22 */ : values)
    total += value;
  for (const int &value : values /* 23 */)
    total += value;
  for (int value : {1, /* 24 */ 2})
    total += value;
  return total;
}

int branches(int value) {
  if (/* 25 */ value == 3) // behind the condition
    value = 4;
  else if (value /* 26 */ == 5)
    value = 6;
  switch (/* 27 */ value /* 28 */) {
  case /* 29 */ 4 /* 30 */:
    value = 0;
  }
  return value /* 31 */;
}

int expressions() {
  int a = /* 32 */ 1, b = 2 /* 33 */;
  int values[3] = {1 /* 34 */, 2 /* 35 */};
  a = add(1 /* 36 */, /* 37 */ 2 /* 38 */);
  if (a == /* 39 */ 3 && /* 40 */ b == 2 /* 41 */)
    a = values[/* 42 */ 0 /* 43 */] /* 44 */;
  a = (a > /* 45 */ b) * /* 46 */ b;
  a = (/* 47 */ a + b /* 48 */) * 2;
  a = 4;
  a = a ? /* 49 */ b : /* 50 */ 0;
  a = -/* 51 */ a + /* 52 */ b++;
  a += (int)/* 53 */ 3.5;
  Pair pair = {1, 2 /* 54 */}, *pointer = /* 55 */ &pair;
  pointer->first = pointer /* 56 */->second;
  pair = Pair{1, 2} /* 57 */;
  a += sum(Pair{3, 4} /* 58 */) + sum(/* 59 */ Pair{});
  a += __is_same(/* 60 */ Pair /* 61 */, Point /* 62 */);
  auto twice = [](int value) { return value /* 63 */ * 2; } /* 64 */;
  return twice(/* 65 */ a) + pointer->first /* 66 */;
}

int macros(int value) {
  if (value > /* 67 */ THREE /* 68 */ && value < 100)
    value = /* 69 */ INCREMENT(value) /* 70 */;
  value =
      1 + /* 71 */ MAXIMUM(value, 2) /* 72 */ + /* 73 */ MAXIMUM(3, 1) /* 74 */;
  return /* 75 */ INCREMENT(value);
}

int main() {
  if (loops() != 26 || branches(3) != 0 || branches(5) != 6)
    return 1;
  if (expressions() != 21 || macros(5) != 11)
    return 2;
  if (size<int> + size<int *> != 3 || Point().x != 3 || Derived().x != 4)
    return 3;
  return 0;
}
