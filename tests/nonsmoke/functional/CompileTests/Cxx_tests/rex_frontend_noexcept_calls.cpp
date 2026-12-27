// Calls of a function parameter in an exception specification.
template <typename F, typename... A>
auto call(F &&f, A &&...a) noexcept(noexcept(f(a...))) -> decltype(f(a...)) {
  return f(a...);
}
template <typename F, typename A>
auto deduced(F &&f, A &&a) noexcept(noexcept(f(a))) {
  return f(a);
}
struct functor {
  int operator()(int i) noexcept { return i; }
  long operator()(long i) { return i; }
};
int add(int a, int b) { return a + b; }

int main() {
  functor f;
  static_assert(noexcept(deduced(f, 1)), "");
  static_assert(!noexcept(deduced(f, 1L)), "");
  static_assert(!noexcept(call(add, 1, 2)), "");
  int three = 3;
  return call(add, 1, 2) - 3 + deduced([](int i) { return i; }, three) - 3 +
         call(f, three) - 3 + call([] { return 0; });
}
