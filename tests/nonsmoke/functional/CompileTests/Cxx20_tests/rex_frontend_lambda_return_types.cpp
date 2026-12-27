// The return type of a lambda expression is written like the one of a function:
// with its aliases, qualified names, decltype and further lambda expressions.

typedef int number;

namespace library {
struct type {
  int value;
};
using alias = type;
template <class T> using same = T;
template <class T> struct box {
  using type = T;
  T value;
};
} // namespace library

int value = 1;

auto ordinary(int x) -> decltype([]() { return 1; }()) { return x; }
decltype([]() { return 1; }()) leading(int x) { return x; }
int parameter(decltype([]() { return 1; }()) x) { return x; }

struct members {
  int first;
  auto get() -> decltype(first);
  decltype(first) set(int x);
  __typeof__(value) other(int x);
};
auto members::get() -> decltype(first) { return first; }
decltype(members::first) members::set(int x) { return first = x; }
__typeof__(value) members::other(int x) { return x; }

template <class T> struct holder {
  T first;
  auto get() -> decltype(first);
  template <class U> decltype(sizeof(U)) size(U u);
};
template <class T> auto holder<T>::get() -> decltype(first) { return first; }
template <class T> template <class U> decltype(sizeof(U)) holder<T>::size(U u) {
  return sizeof(u);
}

int main() {
  auto alias = [](number x) -> number { return x; };
  auto deduced = [](int x) -> decltype(x) { return x; };
  auto dependent = []<class T>(T x) ->
      typename library::box<T>::type { return x; };
  auto qualified = [](int x) -> library::alias { return {x}; };
  auto arguments = [](int x) -> library::same<int> { return x; };
  auto expression = [](auto x) -> decltype(x + 1) { return x; };
  auto placeholder = [](auto x) -> auto { return x; };
  auto reference = [](auto &x) -> auto & { return x; };
  auto pointer = [](auto x) -> const library::box<number> * { return nullptr; };
  auto lambda = [](int x) -> decltype([](int y) { return y; }(1)) { return x; };
  int x = 1;
  reference(x) = 2;
  members object{1};
  holder<int> other{1};
  return alias(1) + deduced(1) + dependent(1) + qualified(1).value +
         arguments(1) + expression(1) + placeholder(1) + (x - 1) +
         (pointer(1) == nullptr) + lambda(1) + ordinary(1) + leading(1) +
         parameter(1) + object.get() + object.set(1) + object.other(1) +
         other.get() + int(other.size(1)) - 21;
}
