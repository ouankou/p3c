// Deduced return types with a constraint, and constraints that share types with
// other templates.
template <typename T> using decayed = __remove_cvref(T);
template <typename T, typename U> inline constexpr bool same = false;
template <typename T> inline constexpr bool same<T, T> = true;
template <typename T, typename... A>
inline constexpr bool constructible = __is_constructible(T, A...);
template <typename T>
concept number = sizeof(T) == 4;
template <typename T, typename U>
concept like = sizeof(T) == sizeof(U);

template <typename T> number auto twice(T t);
template <typename T> number auto twice(T t) { return t + t; }
number auto thrice(auto t) { return t * 3; }
template <typename T> auto trailing(T t) -> like<T> auto { return t; }
struct call {
  template <typename T> constexpr like<T> auto operator()(T t) const {
    return t + 1;
  }
  template <typename T>
    requires number<T>
  constexpr number auto operator()(T *t) const {
    return *t;
  }
};
inline constexpr call object{};
template <typename T> struct box {
  T v;
  number auto get() const { return v; }
  template <typename U> like<U> auto as() const { return U(v); }
};

// Clang gives the type of `t.begin()` in all of these the same node.
template <typename T>
concept range = requires(T &&t) {
  { static_cast<decayed<decltype((t.begin()))>>(t.begin()) } -> number;
};
template <typename T>
concept other_range = !range<T> && requires(T &&t) {
  { static_cast<decayed<decltype((t.begin()))>>(t.begin()) } -> like<char>;
};
struct begin {
  template <typename T>
    requires range<T>
  constexpr auto operator()(T &&t) const noexcept(
      noexcept(static_cast<decayed<decltype((t.begin()))>>(t.begin()))) {
    return static_cast<decayed<decltype((t.begin()))>>(t.begin());
  }
  template <other_range T> constexpr auto operator()(T &&t) const {
    return 10 * static_cast<decayed<decltype((t.begin()))>>(t.begin());
  }
};
struct numbers {
  int begin() { return 1; }
};
struct text {
  char begin() { return 2; }
};

template <typename F, typename... A>
  requires constructible<decayed<F>, F> &&
           (constructible<decayed<A>, A> && ...)
constexpr auto bind(F &&f, A &&...a) {
  return f(a...);
}
template <typename... A>
  requires(same<__remove_cvref(A), A> && ...)
constexpr int select(A &&...) {
  return 1;
}
template <typename... A>
  requires(same<__remove_cvref(A) &, A> && ...)
constexpr int select(A &&...) {
  return 2;
}

int main() {
  int x = 5;
  int sum = twice(1) + thrice(1) + trailing(1) + object(1) + object(&x);
  sum += box<int>{2}.get() + box<int>{2}.as<unsigned>();
  sum += begin()(numbers()) + begin()(text());
  sum += bind([](int a, int b) { return a - b; }, 4, 3);
  sum += select(1, 2) + select(x, x);
  return sum - 42;
}
