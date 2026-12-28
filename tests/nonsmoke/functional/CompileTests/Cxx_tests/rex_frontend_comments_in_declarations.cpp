// The AST has no place for the comments inside of these declarations and
// heads.  They still have to appear once in the written program.

struct Declared /* 1: tag */;
enum class Color : int /* 2: enum */;
template <class T> struct Holder /* 3: template */;
struct Nested {
  struct Inner /* 4: member */;
  enum Kind : int /* 5: member enum */;
};
template <class T> struct Outer {
  struct Inner /* 6: member of a template */;
};
template <class T> struct Outer<T>::Inner {
  T value;
};

struct Point {
  int x, y;
  Point(int value) : x /* 7: name */ (value) /* 8: list */, y(2) /* 9: end */ {}
  Point() /* 10: head */ : Point(3) {}
};
struct Derived : Point {
  Derived() : /* 11: base */ Point(4) {}
};

template <class T, int N> int get() { return N + sizeof(T); }

int sum(int a /* 12: parameter */ = 1, int b = /* 13: default argument */ 2) {
  return a + b;
}

int main() {
  int a = 1 /* 14: declarator */, b = 2;
  int size = sizeof(/* 15: type */ int /* 16: type end */);
  for (; /* 17: no test */; /* 18: no increment */) {
    if (a++ > 3)
      break;
  }
  if (int test = a /* 19: initializer */; /* 20: test */ test > 2)
    b++;
  switch (int kind = 3 /* 21: initializer */; kind) {
  case 3:
    b++;
  }
  b += get<char, /* 22: template argument */ 3>();
  Outer<int>::Inner inner = {5};
  return a + b + size + inner.value + sum() + Point().x + Derived().x - 32;
}
