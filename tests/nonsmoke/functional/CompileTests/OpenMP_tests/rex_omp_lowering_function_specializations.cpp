// The file for the device declares explicit specializations of functions,
// which need the static functions of the source file. Templates keep their
// definitions: they need nothing until something uses them.
#include <cstdio>

static int calls;
static int next() { return ++calls; }
static int twice(int value) { return 2 * value; }

namespace space {
template <typename T, int N = 3> int number() { return N; }
template <> int number<int>() { return next() + 10; }
template <> int number<char, 4>() { return next() + 20; }

template <typename T> const char *text(T *) { return "any"; }
template <> const char *text<const char>(const char *) { return "text"; }

template <typename T> struct outer {
  template <typename U> struct inner {
    int get() const { return 1; }
  };
  outer() {}
  ~outer() {}
  int apply(int (*function)(int), T value) noexcept { return 2; }
  static int make(T value) { return 3; }
  template <typename U> int convert(U) { return 4; }
  operator int() const { return 5; }
  int operator[](int) & { return 6; }
};
} // namespace space

template <> template <> int space::outer<int>::inner<char>::get() const {
  return next() + 30;
}
template <> space::outer<int>::outer() { next(); }
template <> space::outer<int>::~outer() { std::printf("%d\n", next()); }
template <>
int space::outer<int>::apply(int (*function)(int), int value) noexcept {
  return function(value) + next();
}
template <> int space::outer<int>::make(int value) { return next() + value; }
template <> template <> int space::outer<int>::convert<char>(char) {
  return next() + 40;
}
template <> space::outer<int>::operator int() const { return next() + 50; }
template <> int space::outer<int>::operator[](int index) & { return index; }

template <typename... T> int count(T... values) { return sizeof...(values); }
template <> int count(int, char) { return next() + 60; }
template <> __attribute__((noinline)) int count<>() { return next() + 70; }

template <typename T> auto sum(T first, int second) -> decltype(first + second);
template <typename T>
auto sum(T first, int second) -> decltype(first + second) {
  return first + second + next();
}
template <typename T> int size(T value) noexcept(noexcept(value + value)) {
  return sizeof(value) + twice(next());
}

// The declarations keep the default arguments.
int scaled(int value, int (*function)(int) = twice, int count = calls + 1) {
  return count * function(value);
}
struct user {
  int get() const { return scaled(4); }
};

int main() {
  int result = 0;
#pragma omp target map(tofrom : result)
  result = 3;
  std::printf("%d\n", result);
  std::printf("%d\n", space::number<int>());
  std::printf("%d\n", space::number<char, 4>());
  std::printf("%d\n", space::number<long>());
  std::printf("%s %s\n", space::text(&result), space::text("a"));
  space::outer<int>::inner<char> inner;
  space::outer<int> object;
  std::printf("%d\n", inner.get());
  std::printf("%d\n", object.apply(twice, 5));
  std::printf("%d\n", object.make(7));
  std::printf("%d %d\n", object.convert('a'), object.convert(1));
  std::printf("%d %d\n", int(object), object[8]);
  std::printf("%d %d\n", count(1, 'a'), count(1, 2, 3));
  std::printf("%d\n", count());
  std::printf("%ld\n", sum(1L, 2));
  std::printf("%d\n", size('a'));
  std::printf("%d\n", user().get());
}
