// The names of these alias templates own the types that they stand for.
template <typename T> T &&make();
template <typename T> struct wrap {
  T value;
};
template <typename... T> struct list {
  int size() const { return sizeof...(T); }
};
struct Twice {
  int operator()(int value) const { return 2 * value; }
};

template <typename T, typename F>
using result = decltype(make<F &>()(make<T>()));

template <typename T, typename F, typename R = result<T &&, F>>
R apply(F function, T &&value);
template <typename T, typename F, typename R> R apply(F function, T &&value) {
  return function(static_cast<T &&>(value));
}

template <typename T, typename F, typename R = wrap<result<T &&, F>>>
R applyAndWrap(F function, T &&value) {
  return R{function(static_cast<T &&>(value))};
}

template <typename F> struct bound {
  F function;
  template <typename T, typename A>
  using argument = decltype(make<T &>() + make<A &>().size());
  template <typename A>
  using result = decltype(make<F &>()(make<argument<int, A> &&>()));
  template <typename... A, typename R = result<list<A...>>> R operator()(A...) {
    return function(3 + list<A...>().size());
  }
  template <typename T, typename R = result<list<T>>> R run(T value) const;
};
template <typename F>
template <typename T, typename R>
R bound<F>::run(T value) const {
  return function(value);
}

int main() {
  bound<Twice> call{};
  return apply(Twice(), 5) + applyAndWrap(Twice(), 6).value + call(1, 2) +
         call.run(7) - 46;
}
