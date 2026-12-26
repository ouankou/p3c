// Generic lambdas with a written or deduced return type.

namespace detail {
template <typename F, typename P> constexpr auto make(F &f, P &p) {
  return [&](auto &&l, auto &&r) -> bool {
    using L = decltype(l);
    using R = decltype(r);
    return f(p(static_cast<L>(l)), p(static_cast<R>(r)));
  };
}
} // namespace detail
template <typename I, typename F, typename P>
constexpr bool compare(I a, I b, F f, P p) {
  auto c = detail::make(f, p);
  return c(a, b);
}
struct less {
  template <typename T, typename U> constexpr bool operator()(T a, U b) const {
    return a < b;
  }
};
struct same {
  template <typename T> constexpr T operator()(T a) const { return a; }
};
struct user {
  static bool run(int a, int b) { return compare(a, b, less(), same()); }
};

template <typename T> int written(T t) {
  auto f = [](auto l) -> int { return l; };
  auto g = [t](auto l, T r) -> T { return static_cast<T>(l + r + t); };
  return f(t) + g(1, t);
}
template <typename T> auto deduced(T t) {
  auto f = [](auto l) {
    using L = decltype(l);
    return static_cast<L>(l);
  };
  return f(t);
}

int main() {
  auto f = [](auto l) -> bool { return l; };
  auto g = [](auto l, auto r) -> decltype(l + r) { return l + r; };
  if (!f(3) || f(0) || g(1, 2) != 3)
    return 1;
  if (!user::run(1, 2) || compare(3l, 2l, less(), same()))
    return 2;
  return written(2) == 7 && deduced(4) == 4 ? 0 : 3;
}
