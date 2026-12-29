// Some instances of a template are constants that the file for the device
// needs. Others call functions of this file, which only this file does.
#include <cstdio>

static int calls;
static int next() {
  ++calls;
  return 7;
}

struct constant {
  static constexpr int id() { return 3; }
};
struct computed {
  static int id() { return next(); }
};

template <int N> static const int token = N ? next() : 3;
template <int N> static const auto deduced = N ? next() : 3;
template <int N> int (*const pointer)() = N ? (next(), &next) : nullptr;
static_assert(token<0> == 3, "token");
static_assert(deduced<0> == 3, "deduced");
static constexpr auto address = &token<1>;

namespace library {
template <typename T> const int number = T::id();
template <typename T> const int number<T *> = T::id() + 1;
template <typename T> struct table {
  static const int size;
  template <typename U> static const int width;
  struct row {
    static const int length;
  };
};
template <typename T> const int table<T>::size = T::id();
template <typename T>
template <typename U>
const int table<T>::width = U::id() + 2;
template <typename T> const int table<T>::row::length = T::id() + 3;
static_assert(number<constant> == 3, "number");
static_assert(number<constant *> == 4, "pointer");
static_assert(table<constant>::size == 3, "size");
static_assert(table<constant>::width<constant> == 5, "width");
static_assert(table<constant>::row::length == 6, "length");

// The first uses are in the classes that have the templates.
struct owner {
  template <int N> struct entry {
    static const int value;
    int sum() const { return entry<1>::value + value; }
  };
};
template <int N> const int owner::entry<N>::value = N ? next() : 4;
static_assert(owner::entry<0>::value == 4, "entry");

// Only instances of functions use these.
template <typename T> struct list {
  static const int count;
  int get() const { return list<T *>::count; }
};
template <typename T>
const int list<T>::count = sizeof(T) == sizeof(void *) ? next() : 5;
static_assert(list<char>::count == 5, "count");
template <typename T> int get() { return number<T *> + list<T *>::count; }
} // namespace library

namespace program {
using library::number;
inline int first() { return number<computed>; }
inline int nested() { return library::owner::entry<0>().sum(); }
inline int instances() {
  return library::list<char>().get() + library::get<computed>();
}
struct reader {
  int second() const { return library::number<computed *>; }
  int size() const { return library::table<computed>::size; }
  int width() const { return library::table<int>::width<computed>; }
  int length() const { return library::table<computed>::row::length; }
};
// Nothing in front of this function can name its type.
inline int local() {
  struct type {
    static int id() { return 9; }
  };
  return number<type>;
}
} // namespace program

int main() {
  int result = 0;
#pragma omp target map(tofrom : result)
  result = 2;
  program::reader reader;
  std::printf("%d %d %d\n", result, *address, deduced<1> + deduced<0>);
  std::printf("%d %d %d\n", program::first(), reader.second(), reader.size());
  std::printf("%d %d %d\n", reader.width(), reader.length(), program::local());
  std::printf("%d %d\n", program::nested(), program::instances());
  std::printf("%d\n", pointer<1>());
  std::printf("%d\n", calls);
  return 0;
}
