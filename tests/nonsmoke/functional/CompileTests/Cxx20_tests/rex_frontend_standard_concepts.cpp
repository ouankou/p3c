// The concepts of the standard library have no place in the output. So their
// constraints must not have one, either.

#include <concepts>

template <typename T>
  requires std::integral<T>
constexpr T twice(T value) {
  return value + value;
}

template <std::floating_point T> constexpr int kind(T) { return 1; }
template <std::signed_integral T> constexpr int kind(T) { return 2; }
template <std::unsigned_integral T> constexpr int kind(T) { return 3; }

template <typename T>
concept number = std::integral<T> || std::floating_point<T>;

template <number T> struct pair {
  T first;
  T second;
  T sum() const
    requires std::same_as<T, int>
  {
    return first + second;
  }
  T sum() const { return first - second; }
};

struct base {};
struct derived : base {};
static_assert(std::derived_from<derived, base>);
static_assert(!std::derived_from<base, derived>);

template <typename F>
  requires std::invocable<F, int>
int call(F function) {
  return function(20);
}

int main() {
  std::integral auto count = twice(4);
  if (count != 8)
    return 1;
  if (kind(1.5) != 1 || kind(1) != 2 || kind(1U) != 3)
    return 2;
  if (pair<int>{5, 3}.sum() != 8 || pair<long>{5, 3}.sum() != 2)
    return 3;
  if (call([](int value) { return value + 1; }) != 21)
    return 4;
  return 0;
}
