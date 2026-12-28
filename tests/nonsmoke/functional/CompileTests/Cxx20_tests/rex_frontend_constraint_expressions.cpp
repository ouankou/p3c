// Constraints with every kind of expression.  A constraint that belongs to two
// declarations of a function has to mean the same in both.

#include <compare>
#include <typeinfo>

struct text {
  const char *letters;
  text(const char *l = "") : letters(l) {}
};
struct point {
  int x = 1;
  int y;
};
inline int use(text, int = 0) { return 1; }
inline int use(point) { return 2; }
inline int use(int, int) { return 3; }

// The members are declared with the class and defined later in it.
template <typename T> struct expressions {
  int deleted() requires requires(T *p) { delete p; ::delete p; delete[] p; } {
    return 1;
  }
  int identified() requires requires { typeid(T); typeid(int); } { return 1; }
  int thrown() requires requires(T v) { throw v; } { return 1; }
  int defaulted() requires requires { use(text{}); use(T(), 0); } { return 1; }
  int designated() requires requires { point{.x = 1, .y = 2}; point{.y = 2}; } {
    return 1;
  }
  int located() requires requires(T v) { use(v, __builtin_LINE()); } {
    return 1;
  }
  int created() requires requires(T v) { new T(v); ::new T; new T[2]; } {
    return 1;
  }
  int converted() requires requires(T v) {
    static_cast<void>(v);
    (void)v;
    reinterpret_cast<char &>(v);
    const_cast<T &>(v);
  } {
    return 1;
  }
  int accessed() requires requires(T v, point *q, T (&w)[2]) {
    q->x = v;
    (*q).y += v;
    w[0];
  } {
    return 1;
  }
  int literals() requires requires { "text"; L"text"; 'c'; 1.5f; nullptr; 5ull; } {
    return 1;
  }
  int operators() requires requires(T v) {
    v <=> v;
    v++;
    --v;
    !v;
    ~v;
    -v;
    &v;
    v << 1;
    v ^ v;
    v &&v;
    (v, v);
    v *= v;
    v ? v : v;
    sizeof v;
    alignof(T);
    noexcept(v);
  } {
    return 1;
  }
  int sized() requires(sizeof(T{}) == 4) { return 1; }
};

// Every declaration has its own parameters, here with other names.
template <typename T> struct parameters {
  int member(T *a, int b) requires requires { *a + b; };
  int member(T *a, int b) requires requires { a->n; };
  template <typename U> int nested(U a, T b) requires(sizeof(a) == sizeof(b));
  template <typename U> int nested(U a, T b) requires(sizeof(a) > sizeof(b));
};
template <typename T>
int parameters<T>::member(T *x, int y) requires requires { *x + y; } {
  return 1;
}
template <typename T>
int parameters<T>::member(T *x, int y) requires requires { x->n; } {
  return 2;
}
template <typename T>
template <typename U>
int parameters<T>::nested(U x, T y) requires(sizeof(x) == sizeof(y)) {
  return 3;
}
template <typename T>
template <typename U>
int parameters<T>::nested(U x, T y) requires(sizeof(x) > sizeof(y)) {
  return 4;
}
template <typename T> int function(T a, int b) requires(sizeof(a) > sizeof(b));
template <typename T> int function(T a, int b) requires(sizeof(a) < sizeof(b));
template <typename T>
int function(T x, int y) requires(sizeof(x) > sizeof(y)) {
  return 5;
}
template <typename T>
int function(T x, int y) requires(sizeof(x) < sizeof(y)) {
  return 6;
}

// A requires expression with parameters that also uses those of the function,
// and a type written through an alias.
template <typename C, typename T = C> struct basic_name {
  const C *letters;
  constexpr basic_name() noexcept : letters(nullptr) {}
  constexpr basic_name(const C *l) noexcept : letters(l) {}
};
using name = basic_name<char>;
template <typename T, typename U>
concept converts = requires(T t, void (*f)(U)) { f(t); };
template <typename D> struct duration {
  D d;
};
struct zone {
  int n;
  template <typename D> duration<D> convert(const duration<D> &d) const {
    return d;
  }
};
template <typename P> struct traits {};
template <> struct traits<const zone *> {
  static const zone *standard() {
    static zone z = {1};
    return &z;
  }
  static const zone *locate(name) {
    static zone z = {2};
    return &z;
  }
};
template <typename D, typename P = const zone *> class zoned {
  using zones = traits<P>;
  P zone;
  duration<D> time;

public:
  zoned() requires requires { zones::standard(); }
      : zone(zones::standard()), time() {}
  explicit zoned(name n) requires requires { P{zones::locate(name{})}; }
      : zone(zones::locate(n)), time() {}
  zoned(P z, const duration<D> &t) requires requires {
    { z->convert(t) } -> converts<duration<D>>;
  }
      : zone(z), time(z->convert(t)) {}
  zoned(name n, const duration<D> &t) requires requires(P z) {
    { zones::locate(n) } -> converts<P>;
    { z->convert(t) } -> converts<duration<D>>;
  }
      : zoned(zones::locate(n), t) {}
  template <typename E>
  zoned(name n, const duration<E> &t, int) requires converts<E, D> && requires {
    { zones::locate(n) } -> converts<P>;
  }
      : zone(zones::locate(n)), time{D(t.d)} {}
  int number() const { return zone->n * 10 + time.d; }
};

template <typename T> constexpr bool is_small = sizeof(T) <= sizeof(int);

struct counted {
  int n;
};
int main() {
  expressions<int> e;
  int n = 0;
  if (e.deleted() + e.thrown() + e.defaulted() + e.designated() + e.created() +
          e.converted() + e.accessed() + e.literals() + e.operators() +
          e.sized() !=
      10)
    return 1;
  counted c{};
  parameters<int> p;
  parameters<counted> q;
  if (p.member(&n, 0) != 1 || q.member(&c, 0) != 2 || p.nested(0u, 1) != 3 ||
      p.nested(0.5, 1) != 4 || function(0.5, 1) != 5 || function('c', 1) != 6)
    return 2;
  duration<int> d{3};
  zoned<int> standard, located("a"), at(traits<const zone *>::standard(), d),
      both("b", d), other("c", duration<char>{4}, 0);
  if (standard.number() != 10 || located.number() != 20 || at.number() != 13 ||
      both.number() != 23 || other.number() != 24)
    return 3;
  auto small = [](auto a) requires is_small<decltype(a)> { return 1; };
  auto doubled = []<typename T>(T a) requires requires(T b) { a + b; } {
    return a + a;
  };
  if (small('c') != 1 || doubled(2) != 4)
    return 4;
  return 0;
}
