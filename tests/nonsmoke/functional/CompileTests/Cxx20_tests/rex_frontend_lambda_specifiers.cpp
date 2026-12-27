// A lambda expression has template parameters, constraints, an exception
// specification, specifiers and attributes like a function.

namespace library {
template <class T>
concept word = sizeof(T) == 4;
template <class T, int N>
concept sized = sizeof(T) == N;
template <class T> constexpr bool is_word = sizeof(T) == 4;
struct type {
  int value;
};
template <class T> struct box {
  T value;
};
constexpr int four = 4;
} // namespace library

template <class T, class U> struct same {
  static constexpr bool value = false;
};
template <class T> struct same<T, T> {
  static constexpr bool value = true;
};

#define CONSTANT constexpr
#define IDENTITY [](int x) constexpr { return x; }

int exceptions() {
  auto never = [](int x) noexcept { return x; };
  auto sometimes = [](int x) noexcept(sizeof(x) == 1) { return x; };
  auto always = [](int x) noexcept(sizeof(x) != 1) { return x; };
  auto operand = [](auto x) noexcept(noexcept(x + 1)) { return x; };
  auto old = [](int x) throw() { return x; };
  auto no_parameters = [] noexcept { return 1; };
  auto nested = [](int x) noexcept(noexcept(
                    [](int y) noexcept { return y; }(1))) { return x; };
  static_assert(noexcept(never(1)) && !noexcept(sometimes(1)) &&
                noexcept(always(1)) && noexcept(operand(1)) &&
                noexcept(old(1)) && noexcept(no_parameters()) &&
                noexcept(nested(1)));
  return never(1) + sometimes(1) + always(1) + operand(1) + old(1) +
         no_parameters() + nested(1) - 7;
}

template <class F, class... T>
concept callable = requires(F f, T... arguments) { f(arguments...); };

int templates() {
  int numbers[3] = {1, 2, 3};
  auto size = []<class T, int N>(T(&)[N]) { return N; };
  auto limited = []<library::word T>(T x) { return int(x); };
  auto defaults = []<class T, class U = library::type, int N = library::four,
                     class V = library::box<library::type>>(T x) {
    return x + N + int(sizeof(U) + sizeof(V));
  };
  auto unwrap = []<template <class> class B, class T>(B<T> b) {
    return b.value;
  };
  auto pack = []<class... T>(T... x) { return (int(x) + ... + 0); };
  auto dependent = []<class T>(T x, library::box<T> y) { return x + y.value; };
  auto placeholder = [](auto x, library::box<decltype(x)> y) {
    return x + y.value;
  };
  return size(numbers) + limited(1) + defaults(1) +
         unwrap(library::box<int>{1}) + pack(1, 2, 3) +
         dependent(1, library::box<int>{1}) + placeholder(1, {1}) - 28;
}

int constraints() {
  auto ahead = []<class T>
    requires library::is_word<T> && (sizeof(library::box<T>) == 4)
  (T x) { return int(x); };
  auto behind = [](auto x)
    requires library::is_word<decltype(x)>
  { return int(x); };
  auto both = []<class T>
    requires library::is_word<T>
             (T x) mutable noexcept -> int
               requires library::word<T>
  { return int(x); };
  auto written = [](library::word auto x) { return int(x); };
  auto arguments = [](library::sized<4> auto x, auto... y) {
    return x + int(sizeof...(y));
  };
  static_assert(callable<decltype(ahead), int> &&
                !callable<decltype(ahead), char>);
  static_assert(callable<decltype(behind), int> &&
                !callable<decltype(behind), char>);
  static_assert(callable<decltype(both), int> &&
                !callable<decltype(both), char>);
  static_assert(callable<decltype(written), int> &&
                !callable<decltype(written), char>);
  static_assert(callable<decltype(arguments), int, char> &&
                !callable<decltype(arguments), char, char>);
  static_assert(noexcept(both(1)));
  return ahead(1) + behind(1) + both(1) + written(1) + arguments(1, 2, 3) - 7;
}

int specifiers() {
  auto constant = [](int x) constexpr { return x; };
  auto unwritten = [](int x) { return x; };
  auto all = [](int x) mutable constexpr noexcept -> int { return x; };
  auto macro = []<class T>(T x) CONSTANT
    requires library::word<T>
  {
    constexpr int y = 1;
    return x + y;
  };
  auto expanded = IDENTITY;
  auto no_parameters = [] constexpr { return 1; };
  auto immediate = [](int x) consteval { return x; };
  auto no_object = [](int x) static { return x; };
  auto no_object_template = []<class T>(T x) static noexcept { return x; };
  static_assert(constant(1) == 1 && unwritten(1) == 1 && macro(1) == 2 &&
                expanded(1) == 1 && immediate(1) == 1);
  int (*function)(int) = no_object;
  return constant(1) + unwritten(1) + all(1) + macro(1) + expanded(1) +
         no_parameters() + immediate(1) + no_object(1) + function(1) +
         no_object_template(1) - 11;
}

int attributes() {
  auto separate = [](int x) __attribute__((noinline)) { return x; };
  auto no_effects = [](int x) __attribute__((const)) mutable noexcept -> int {
    return x;
  };
  auto unused = [](int x) __attribute__((unused, always_inline)) { return x; };
  auto standard = [] [[nodiscard]] (int x) { return x; };
  auto no_parameters = [] [[nodiscard]] { return 1; };
  return separate(1) + no_effects(1) + unused(1) + standard(1) +
         no_parameters() - 5;
}

template <class T> struct holder {
  T value;
  int in_method() {
    auto add = [this]<class U>(U u) noexcept(sizeof(T) == 4)
      requires(sizeof(U) == sizeof(T))
    { return value + u; };
    auto call = [&](auto u)
      requires library::word<decltype(u)>
    { return add(u); };
    static_assert(noexcept(add(T())));
    return call(T(1));
  }
  int constant() {
    auto call = [](T x) constexpr { return x; };
    static_assert(call(T(1)) == 1);
    return call(value);
  }
};

struct members {
  int first = []<class T>(T x) noexcept { return x; }(4);
  int (*second)(int) = [](int x) noexcept { return x; };
};

template <class T> int in_function(T t) {
  auto outer = [](int x) noexcept {
    return [x]<class U>(U y) mutable noexcept(false) {
      x += y;
      return x;
    };
  };
  return [](auto... x) noexcept {
    return (x + ...);
  }(t, []<class U>(U u) noexcept { return u; }(t), outer(1)(2));
}

int main() {
  holder<int> object{2};
  members others;
  return exceptions() + templates() + constraints() + specifiers() +
         attributes() + object.in_method() + object.constant() + others.first +
         others.second(1) + in_function(3) - 19;
}
