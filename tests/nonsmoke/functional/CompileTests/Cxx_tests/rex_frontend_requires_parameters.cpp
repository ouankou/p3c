// The parameters of a requires-expression are no variables, and nothing in it
// is evaluated.
template <typename T> struct wrapper {
  using type = T;
  T value;
};

template <typename T>
concept has_type = requires { typename T::type; };

template <typename T>
int in_clause(T)
  requires requires(T value) { value + 1; }
{
  return 0;
}

template <typename T>
concept adds = requires(T a, T b) {
  a + b;
  { a - b } noexcept;
  requires sizeof(a) > 1;
};

template <typename T> int in_body(T x) {
  int result = 0;
  if constexpr (requires(T y) { y + result; })
    result += x;
  result += requires { x + 1; } ? 1 : 0;
  bool both = result > 1 && requires(T y, int z) { y * z; };
  while (requires(T y) { -y; } && result < 10)
    ++result;
  return result + both;
}

int in_function(int x) {
  const bool possible = requires(int y) { x + y; };
  return possible ? x : 0;
}

struct counter {
  int value;
  template <typename T> int next(T step) {
    int own = 1;
    const bool possible = requires {
      value += step;
      this->value;
      own = step;
      ++own;
    };
    return possible ? value + own : 0;
  }
};

template <typename... T> int count(T... values) { return sizeof...(values); }

int main() {
  static_assert(adds<int> && has_type<wrapper<int>> && !has_type<int>);
  return in_clause(1) + in_body(2) - 11 + in_function(3) - 3 + count(1, 2) - 2 +
         counter{4}.next(1) - 5;
}
