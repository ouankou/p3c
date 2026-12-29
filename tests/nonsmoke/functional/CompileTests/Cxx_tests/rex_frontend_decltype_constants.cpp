// `decltype` of a constant in a template.  It is const, also if only constexpr
// says so.  The type of a function has no const for its parameters.
template <typename T> struct is_const {
  static const bool value = false;
};
template <typename T> struct is_const<const T> {
  static const bool value = true;
};

template <typename T, int N> struct box {
  static constexpr T one = 1;
  static constexpr T list[2] = {1, 2};
  static constexpr const T *pointer = nullptr;
  static const T written = 4;
  decltype(one) get() const;
  auto get_pointer() const -> decltype(pointer);
  const decltype(one) *first(decltype(list) *p) const;
  int parameters(decltype(one) a, decltype(written) b,
                 decltype(box::one) c) const;
  int plain(T a) const { return a; }
  static_assert(is_const<decltype(one)>::value, "");
  static_assert(is_const<decltype(pointer)>::value, "");
};
template <typename T, int N> constexpr T box<T, N>::list[2];
template <typename T, int N> auto box<T, N>::get() const -> decltype(one) {
  decltype(one) x = 3;
  decltype(list) y = {1, 2};
  static_assert(is_const<decltype(x)>::value, "");
  return x + y[0];
}
template <typename T, int N>
auto box<T, N>::get_pointer() const -> decltype(pointer) {
  return pointer;
}
template <typename T, int N>
auto box<T, N>::first(decltype(list) *p) const -> const decltype(one) * {
  return &(*p)[0];
}
template <typename T, int N>
int box<T, N>::parameters(decltype(one) a, decltype(written) b,
                          decltype(box::one) c) const {
  int (box::*same_type)(T) const = &box::plain;
  return a + b + c + (this->*same_type)(1);
}

template <typename T> int local() {
  constexpr T a = 1;
  const T b = 2;
  constexpr T list[] = {1, 2};
  decltype(a) c = 2;
  decltype(list) d = {3, 4};
  struct inner {
    decltype(a) *p;
    decltype(a) get() const { return *p; }
  };
  auto first = [](decltype(a) v) -> decltype(a) { return v; };
  auto second = [](decltype(b) v) { return v + 1; };
  inner i{&c};
  return first(d[1]) + second(d[0]) + i.get();
}

int main() {
  box<int, 1> b;
  const int (*p)[2] = &box<int, 1>::list;
  return b.get() - 4 + *b.first(p) - 1 + b.parameters(1, 2, 3) - 7 +
         local<int>() - 10 + (b.get_pointer() != nullptr);
}
