// Directives inside of declarations of constructors, and members that a macro
// defines.
struct base {
  int i = 4;
};
struct lock : private base {
#ifndef NOT_DEFINED
  constexpr
#endif
      lock() noexcept = default;
  int get() const { return i; }
};
struct plain : base {
#ifndef NOT_DEFINED
  constexpr
#endif
      plain() {}
  plain(int)
#ifndef NOT_DEFINED
      noexcept
#endif
  {
  }
  plain(
#ifndef NOT_DEFINED
      char c
#else
      long c
#endif
      ) : own(c) {}
  plain(const plain &)
#ifndef NOT_DEFINED
      = default;
#else
      ;
#endif
  int own = 5;
};
struct outside : base {
  outside();
  outside(int);
};
#ifndef NOT_DEFINED
inline
#endif
    outside::outside() {}
#ifndef NOT_DEFINED
inline
#endif
    outside::outside(int) : base() {}

struct part {
  int i;
  part(int i = 0) : i(i) {}
};
struct whole {
  part a, b;
  whole() : a(1)
#ifdef NOT_DEFINED
    , b(3)
#endif
  { b.i += 2; }
  whole(int n) : a(n)
#if 1
    , b(4)
#endif
  {}
  whole(char) noexcept
#ifdef NOT_DEFINED
  : a(9)
#endif
  {}
  whole(long);
};
inline whole::whole(long)
  : a(5)
#ifdef NOT_DEFINED
  , b(6)
#endif
{ }

template <typename T> struct box {
  T item;
  box &operator*=(const box &);
  box &operator<<=(const box &);
  template <typename D> box &operator*=(const D &);
  template <typename D> box &operator+=(const D &);
  template <typename D> box &set(const D &);
};
#define DEFINE(op, name)                                                       \
  template <typename T> inline box<T> &box<T>::operator op##=(const box<T> &b) { \
    name(item, b.item);                                                        \
    return *this;                                                              \
  }
#define DEFINE_FOR_ALL(op, name)                                               \
  template <typename T> template <typename D>                                  \
  inline box<T> &box<T>::operator op##=(const D &d) {                          \
    name(item, d);                                                             \
    return *this;                                                              \
  }
#define SETTER(name)                                                           \
  template <typename T>                                                        \
  template <typename D>                                                        \
  box<T> &box<T>::name(const D &d) {                                           \
    item = d;                                                                  \
    return *this;                                                              \
  }
template <typename T, typename D> void times(T &a, D b) { a *= b; }
template <typename T, typename D> void sum(T &a, D b) { a += b; }
template <typename T, typename D> void left(T &a, D b) { a <<= b; }
DEFINE(*, times)
DEFINE(<<, left)
DEFINE_FOR_ALL(*, times)
DEFINE_FOR_ALL(+, sum)
SETTER(set)

int main() {
  if (lock().get() != 4 || plain().own != 5 || plain(3).i != 4 ||
      plain('c').own != 'c' || outside().i != 4 || outside(1).i != 4)
    return 1;
  whole w, v(3), x('c'), y(1l);
  if (w.a.i != 1 || w.b.i != 2 || v.a.i != 3 || v.b.i != 4 || x.a.i != 0 ||
      y.a.i != 5)
    return 2;
  box<int> a = {3}, b = {4};
  a *= b;
  a <<= box<int>{1};
  a *= 'a';
  a += 2.0;
  b.set('c');
  return a.item == 24 * 'a' + 2 && b.item == 'c' ? 0 : 3;
}
