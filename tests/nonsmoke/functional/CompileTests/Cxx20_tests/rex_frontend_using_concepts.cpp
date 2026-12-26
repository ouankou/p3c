// Concepts named by using declarations and constrained partial
// specializations that are declared ahead of their definitions.
namespace library {
namespace detail {
template <typename T, typename U>
concept same_size = sizeof(T) == sizeof(U);
template <typename T>
concept small = sizeof(T) < 8;
template <typename T> constexpr bool always = true;
} // namespace detail
using detail::small;

template <typename T> struct traits;
template <typename T>
  requires small<T>
struct traits<T *>;
template <typename T> struct traits {
  static constexpr int value = 0;
};
template <typename T>
  requires small<T>
struct traits<T *> {
  using type = T;
  static constexpr int value = 1;
};
} // namespace library

using library::detail::same_size;
namespace other {
using library::small;
}

template <other::small T> int select(T) { return 1; }
template <typename T>
  requires same_size<T, double>
int select(T) {
  return 2;
}

template <typename T> int in_function(T) {
  using library::detail::always;
  using library::detail::same_size;
  if constexpr (same_size<T, int>)
    return always<T> ? 1 : 2;
  return 3;
}

struct member {
  int get() {
    using library::detail::same_size;
    return same_size<int, int>;
  }
};

int main() {
  using library::detail::small;
  library::traits<int *>::type one = 1;
  return select(1) - 1 + select(1.0) - 2 + in_function(1) - 1 +
         in_function('a') - 3 + member{}.get() - 1 + small<double> +
         library::traits<int *>::value - one + library::traits<double *>::value;
}
