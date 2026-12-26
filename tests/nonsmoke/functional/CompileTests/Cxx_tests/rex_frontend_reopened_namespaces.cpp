// Declarations of a namespace that another part of it needs before the source
// reaches them.
namespace lib {
template <typename T> struct later;
template <typename T> struct user {
  friend struct later<T>;
};
template <> struct user<int> {
  friend struct later<int>;
  later<int> make();
};
struct flag {
  int n = 0;
};
} // namespace lib

namespace lib {
// Typedefs that define their type.
typedef enum order { relaxed, strict } order;
typedef struct part {
  int v;
} part;
typedef part *part_pointer;
typedef enum { small, large } size;
inline order get() { return strict; }

// The class of the lambda is needed before the body that has it.
struct wrap {
  template <typename F> explicit wrap(F &f) { f(); }
};
template <typename F, typename... Args>
int call(flag &once, F &&f, Args &&...args) {
  auto callable = [&] { once.n += f(args...); };
  wrap w(callable);
  return once.n;
}
} // namespace lib

namespace lib {
template <> struct later<int> {
  order o = strict;
  size s = large;
  part p = {1};
  part_pointer q = &p;
  static order f(order x = relaxed) { return x; }
};
inline later<int> user<int>::make() { return later<int>(); }

inline auto make() {
  struct local {
    int v = 2;
  };
  return local();
}
template <typename T> auto twice(T t) {
  struct pair {
    T a, b;
    int sum() { return a + b; }
  };
  return pair{t, t};
}
inline auto adder(int n) {
  return [n](int m) { return n + m; };
}
struct caller {
  int run() {
    return call(state, [](int a, int b) { return a - b; }, 5, 3);
  }
  int rest() { return make().v + twice(3).sum() + adder(1)(2); }
  flag state;
};
} // namespace lib

// Pragmas in the parts of a namespace.
namespace pragmas {
#pragma GCC visibility push(default)
#pragma GCC diagnostic push
} // namespace pragmas
namespace pragmas {
template <typename T, T v> struct constant {
  static T get() { return v; }
};
#pragma GCC diagnostic ignored "-Wunused"
template <bool v> using flag = constant<bool, v>;
using no = flag<false>;
_Pragma("GCC diagnostic pop")
struct last {
  no member;
};
#pragma GCC visibility pop
} // namespace pragmas
extern "C++" {
namespace pragmas {
_Pragma("GCC diagnostic push")
_Pragma("GCC diagnostic ignored \"-Wunused\"") static int value = 3;
#pragma GCC diagnostic pop
typedef int number;
inline namespace b {
#pragma GCC visibility push(hidden)
#pragma GCC visibility pop
}
inline namespace b {
struct inner {
  number i;
};
} // namespace b
extern number n;
} // namespace pragmas
}
namespace pragmas {
number n = value;
}

int main() {
  lib::later<int> l = lib::user<int>().make();
  if (l.o != lib::strict || l.p.v != 1 || l.f() != lib::relaxed ||
      l.s != lib::large)
    return 1;
  lib::caller c;
  if (c.run() != 2 || c.rest() != 11)
    return 2;
  pragmas::last p;
  pragmas::inner i = {pragmas::n};
  return p.member.get() || i.i != 3 ? 3 : 0;
}
