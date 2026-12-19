// A type trait's type argument can be a pack expansion, as in libstdc++'s
// `__is_constructible(_Tp, _Args...)`.  The generated code must keep the
// ellipsis, or the pattern contains an unexpanded parameter pack.

template <bool B> struct bool_constant {
  static constexpr bool value = B;
};

template <typename T, typename... Args>
using is_constructible_impl = bool_constant<__is_constructible(T, Args...)>;

template <typename T, typename... Args>
struct is_trivially_constructible_from_references
    : bool_constant<__is_trivially_constructible(T, const Args &...)> {};

struct pair {
  pair(int, long) {}
};

int main() {
  return is_constructible_impl<pair, int, long>::value &&
                 !is_constructible_impl<pair, int>::value &&
                 is_trivially_constructible_from_references<int, int>::value
             ? 0
             : 1;
}
