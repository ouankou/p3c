// The outlined functions stand at global scope.  There, the template arguments
// of the instances that a region uses need qualifiers, because equal names of
// the global scope mean something else.
#include <cstddef>
#include <cstdio>

int number = 70;
int call() { return 90; }
constexpr int five = 50;
enum color { green, black, red, blue };
enum class shade { dark = 30 };
struct kind {
  char text[77];
};
template <color C> struct box {
  int value = 10 * C;
};

namespace lib {
int number = 7;
int call() { return 9; }
constexpr int five = 5;
enum color { red, blue = 5 };
enum class shade : unsigned char { dark = 3 };
struct kind {
  int first, second;
  enum part { one = 8 };
  int get() { return first; }
};
template <color C> struct box {
  int value = C;
};

template <auto V> struct constant {
  int value = int(V);
  static int get() { return int(V) + 1; }
  enum item { last = 6 };
  struct part {
    int rest = 2;
    static int both() { return int(V) + 2; }
  };
};
template <int *P> struct pointer {
  static int get() { return *P; }
};
template <int &R> struct reference {
  static int get() { return R; }
};
template <int (*F)()> struct function {
  static int get() { return F(); }
};
template <int kind::*M> struct member {
  static int get() { return kind{3, 4}.*M; }
};
template <int (kind::*F)()> struct method {
  static int get() { return (kind{3, 4}.*F)(); }
};
template <typename T> struct type {
  static int get() { return sizeof(T); }
};
template <template <color> class T, color... C> struct boxes {
  static int get() { return (0 + ... + T<C>().value); }
};

int constants() {
  int result = 0;
  auto a = constant<blue>();
  auto b = constant<color(red | 2)>();
  auto c = constant<shade::dark>();
  auto d = constant<std::byte{6}>();
  auto e = constant<kind::one>();
  auto f = constant<five>();
  auto part = constant<blue>::part();
  auto *address = &a;
#pragma omp parallel num_threads(1) reduction(+ : result)
  {
    decltype(a) own;
    auto copy = part;
    result += a.value + b.value + c.value + d.value + e.value + f.value;
    result += a.get() + b.get() + c.get() + d.get() + e.get() + f.get();
    result += own.value + copy.rest + part.both() + address->value;
    result += constant<blue>::last + constant<shade(6)>::part::both();
  }
  return result;
}

int references() {
  int result = 0;
  auto a = pointer<&number>();
  auto b = reference<number>();
  auto c = function<call>();
  auto d = member<&kind::second>();
  auto e = method<&kind::get>();
  auto f = type<kind>();
  auto g = type<box<blue>[five]>();
  auto h = boxes<box, red, blue>();
#pragma omp parallel num_threads(1) reduction(+ : result)
  {
    result += a.get() + b.get() + c.get() + d.get() + e.get();
    result += f.get() + g.get() + h.get();
    result += pointer<&number>::get() + function<&call>::get();
  }
  return result;
}
} // namespace lib

int main() {
  std::printf("%d %d\n", lib::constants(), lib::references());
  return 0;
}
