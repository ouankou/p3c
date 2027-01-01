// Deduced class types, deduction guides, decltype as a base class, and
// structured bindings.
namespace std {
template <typename T> struct tuple_size;
template <unsigned long N, typename T> struct tuple_element;
} // namespace std

namespace lib {
template <typename T> struct is_small {
  static constexpr bool value = sizeof(T) < 3;
};
template <bool B, typename T = void> struct enable {};
template <typename T> struct enable<true, T> {
  typedef T type;
};
template <bool B, typename T> using enable_t = typename enable<B, T>::type;

// Guides that share the parameters of their class template.
template <typename A, typename B> struct duo;
template <typename A, typename B> struct duo {
  A first;
  B second;
  struct zero {
    zero(int zero::*) {}
    int none() const { return 0; }
  };
  duo(A a, B b) : first(a), second(b) {}
  template <typename U, enable_t<is_small<U>::value && !is_small<A>::value,
                                 bool> = false>
  duo(U &&u, zero z, int) : first(u), second(z.none()) {}
};
template <typename A, typename B> duo(A, B) -> duo<A, B>;
template <typename A, int N> struct row {
  A data[N];
  struct at {
    int index;
    at(int i) : index(i) {}
  };
  A get(at i) const { return data[i.index]; }
};
template <typename A, typename... As> row(A, As...) -> row<A, 1 + sizeof...(As)>;
template <typename S> struct fun;
template <typename R, typename... As> struct fun<R(As...)> {
  R (*call)(As...);
  fun(R (*f)(As...)) : call(f) {}
};
template <typename R, typename... As> fun(R (*)(As...)) -> fun<R(As...)>;
template <typename T> struct one {
  T item;
  one(T t) : item(t) {}
};

struct yes {
  static const bool value = true;
  typedef int type;
};
template <typename T> struct wrap {
  T item;
};
yes make();
template <typename T> auto pick(T) -> wrap<T>;
extern yes object;
struct outer {
  static yes member();
  struct inner {
    int depth = 4;
  };
  static inner nested();
};
struct near : decltype(make()) {};
} // namespace lib

inline int twice(int i) { return 2 * i; }
template <typename T> T deduced(T t) {
  lib::one o(t);
  lib::one<T> p(t);
  return o.item + p.item;
}
static lib::one g(4);
static const ::lib::one h(5);

struct plain : decltype(lib::make()) {
  type own = 3;
};
template <typename... Ts> struct all : decltype(lib::make()) {};
template <typename T> struct dependent : decltype(lib::pick(T())) {
  using dependent::wrap::item;
};
struct chosen : private decltype(lib::pick(3)) {
  void set(int i) { item = i; }
  int get() const { return item; }
};
struct several : virtual public decltype(lib::object),
                 decltype(lib::outer::nested()),
                 chosen {
  struct more : decltype(lib::outer::member()) {
    type own = 5;
  };
};

struct point {
  int x, y;
};
class named {
  point p;

public:
  named(int x, int y) : p{x, y} {}
  template <int N> int get() const { return N ? p.y : p.x; }
};
template <> struct std::tuple_size<named> {
  static const int value = 2;
};
template <unsigned long N> struct std::tuple_element<N, named> {
  typedef const int type;
};
inline int sum(point p) {
  auto [x, y] = p;
  int a[2] = {1, 2};
  auto &[f, s] = a;
  return x + y + f + s;
}
template <typename T> int both(T value) {
  if (auto &&[one, two] = lib::duo<T, int>(value, 2); one < two)
    return one * two;
  auto [first, second] = named(value, 3);
  return first + second;
}
inline auto twice_sum = [](point p) {
  auto [a, b] = p;
  return 2 * (a + b);
};

int main() {
  lib::duo d(1, 2.5);
  lib::duo e = d;
  lib::duo<int, char> z('a', 0, 1);
  lib::row r = {4, 5, 6};
  if (d.first != 1 || e.second != 2.5 || z.first != 'a' || z.second != 0 ||
      r.get(2) != 6)
    return 1;
  lib::fun f(twice);
  lib::one p = lib::one(5);
  auto q = lib::one{6};
  static lib::one k(4);
  auto *made = new lib::one(3);
  const int three = made->item;
  delete made;
  if (f.call(3) != 6 || p.item != 5 || q.item != 6 || k.item != 4 ||
      three != 3 || deduced(2) != 4 || g.item + h.item != 9)
    return 2;
  several s;
  s.set(1);
  several::more m;
  dependent<char> c;
  c.item = 2;
  auto local = [] { return lib::wrap<short>{7}; };
  struct here : decltype(local()) {
  } t;
  t.item = 6;
  if (!plain::value || !all<int>::value || !lib::near::value || s.get() != 1 ||
      s.depth != 4 || m.own != 5 || plain().own != 3 || c.item != 2 ||
      t.item != 6)
    return 3;
  auto [x, y] = point{3, 4};
  return sum({x, y}) == 10 && both(1) == 2 && both(5) == 8 &&
                 twice_sum({1, 1}) == 4
             ? 0
             : 4;
}
