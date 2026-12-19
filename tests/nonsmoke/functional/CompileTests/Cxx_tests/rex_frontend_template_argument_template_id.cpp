// An expression template argument can call a function template through an
// explicit template-id whose arguments cannot be deduced, as in GCC 16's
// `noexcept(::new (std::declval<void *>()) _Tp(std::declval<_Args>()...))`.
// The generated code must keep `<void *>`, whether or not the enclosing
// argument is dependent.

#include <new>

template <typename T> T &&declval_like() noexcept;

template <bool B> struct bool_constant {
  static constexpr bool value = B;
};

struct thrower {
  thrower(int) noexcept(false) {}
};

struct nothrow_int_reference : bool_constant<noexcept(declval_like<int>())> {};

template <typename T>
struct nothrow_pointer_reference
    : bool_constant<noexcept(declval_like<void *>())> {};

template <typename T, typename... Args>
struct nothrow_new_constructible
    : bool_constant<noexcept(::new (declval_like<void *>())
                                 T(declval_like<Args>()...))> {};

int main() {
  return nothrow_int_reference::value &&
                 nothrow_pointer_reference<int>::value &&
                 nothrow_new_constructible<int, int>::value &&
                 !nothrow_new_constructible<thrower, int>::value
             ? 0
             : 1;
}
