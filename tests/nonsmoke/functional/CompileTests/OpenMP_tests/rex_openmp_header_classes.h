#ifndef REX_OPENMP_HEADER_CLASSES_H
#define REX_OPENMP_HEADER_CLASSES_H

// Classes whose friends, constructors and conversion functions have no place in
// the AST, because they are in a header

namespace lib {
struct Value {
  friend unsigned operator<<(Value, int);
};
struct Source {
  operator int() const;
};
struct Zero {
  Zero(Zero *);
};
struct Number {
  Number(int);
  Number(double);
  template <class T> Number(T *);
};
struct Tagged {
  template <class T> Tagged(T *);
  Tagged(const char *);
};
struct Base {
  Base(int, int = 0);
  operator long() const;
};
struct Derived : Base {
  using Base::Base;
};
struct Explicit {
  explicit Explicit(int);
  Explicit(const char *);
};
template <class T> struct Box {
  Box(T);
  Box(const Box &);
  template <class U> Box(U *);
  operator T() const;
};

long operator+(Value, Zero);
int operator-(Value, Number);
char operator*(Value, Base);
short operator/(Value, Derived);
bool operator%(Value, Explicit);
unsigned long operator%(Value, int);
double operator&(Value, Box<int>);
float operator|(Value, Tagged);
} // namespace lib

#endif
