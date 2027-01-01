// All uses of an instance share its template arguments.  In each scope, their
// names need other qualifiers, and the global scope has equal names.
#include <cstddef>

int number = 70;
int call() { return 90; }
enum color { green, black, red, blue };
enum class shade { dark = 30 };
struct kind {
  char text[77];
  enum { one = 1 };
};

namespace lib {
int number = 7;
int call() { return 9; }
enum color { red, blue = 5 };
enum class shade : unsigned char { dark = 3 };
struct kind {
  int first, second;
  enum part { one = 8 };
  int get() { return first; }
  static int call() { return 6; }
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
template <color C, kind::part P = kind::one> struct colored {
  static int get() { return 10 * C + P; }
};
template <shade S, std::byte B = std::byte{5}> struct shaded {
  static int get() { return 10 * int(S) + int(B); }
};
template <auto V> struct any {
  static int get() { return int(V); }
};
template <color... C> struct several {
  static int get() { return (0 + ... + int(C)); }
};
template <typename T> struct type {
  static int get() { return sizeof(T); }
};

pointer<&number> a;
reference<number> b;
function<call> c;
function<kind::call> d;
member<&kind::second> e;
method<&kind::get> f;
colored<blue> g;
colored<color(red | 2)> h;
shaded<shade::dark> i;
shaded<shade(6), std::byte(7)> j;
any<blue> k;
several<red, blue, blue> l;
type<colored<blue> *> m;
type<kind[blue]> n;

int inside() {
  auto x = ::lib::a;
  decltype(b) y;
  return x.get() + y.get() + decltype(g)::get();
}

// The return type of a function stands around the function, which can be
// defined outside of its class or namespace.
typedef function<call> short_function;
short_function make();
struct owner {
  static int call() { return 2; }
  struct part {
    char text[3];
  };
  template <int (*F)(), typename T> struct both {
    static int get() { return 10 * F() + sizeof(T); }
  };
  typedef both<call, part> short_both;
  short_both make();
  short_both pass(short_both *);
  auto trailing() -> short_both;
  static short_both item;
};
} // namespace lib

lib::function<lib::call> lib::make() { return {}; }
lib::owner::both<lib::owner::call, lib::owner::part> lib::owner::make() {
  return {};
}
lib::owner::short_both lib::owner::pass(short_both *value) { return *value; }
auto lib::owner::trailing() -> short_both { return {}; }
lib::owner::short_both lib::owner::item;

lib::pointer<&lib::number> first;
lib::colored<lib::blue> second;
namespace other {
int number = 700;
using lib::colored;
auto a = lib::a;
auto g = lib::g;
colored<lib::red> own;
int inside() { return decltype(a)::get() + decltype(g)::get() + own.get(); }
} // namespace other

int main() {
  int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1
  auto a = lib::a;
  auto b = lib::b;
  auto c = lib::c;
  auto d = lib::d;
  auto e = lib::e;
  auto f = lib::f;
  auto g = lib::g;
  auto h = lib::h;
  auto i = lib::i;
  auto j = lib::j;
  auto k = lib::k;
  auto l = lib::l;
  auto m = lib::m;
  auto n = lib::n;
  CHECK(a.get() == 7 && b.get() == 7 && c.get() == 9 && d.get() == 6);
  CHECK(e.get() == 4 && f.get() == 3 && g.get() == 58 && h.get() == 28);
  CHECK(i.get() == 35 && j.get() == 67 && k.get() == 5 && l.get() == 10);
  CHECK(m.get() == sizeof(void *) && n.get() == 10 * sizeof(int));
  CHECK(first.get() == 7 && second.get() == 58);
  CHECK(lib::inside() == 72 && other::inside() == 7 + 58 + 8);
  auto made = lib::make();
  auto both = lib::owner().make();
  CHECK(made.get() == 9 && both.get() == 23);
  CHECK(lib::owner().pass(&both).get() == 23 && lib::owner::item.get() == 23);
  CHECK(lib::owner().trailing().get() == 23);
  return errors;
}
