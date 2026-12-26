// A decltype specifier ahead of ::, with and without template parameters in it.
template <typename T> struct identity {
  using type = T;
  static constexpr int value = 3;
  static int get() { return 4; }
  template <typename U> using pick = U;
  template <typename U> static U make() { return U(5); }
};
template <typename T> identity<T> make(T) { return {}; }
struct empty {};

struct known_base : decltype(make(1)) {};

int known() {
  int i = 0;
  decltype(make(i))::type member = 1;
  decltype(make(i))::pick<int> alias = 2;
  return member + alias + decltype(make(i))::value + decltype(make(i))::get() +
         known_base::value;
}

template <typename T> struct dependent_base : decltype(make(T())) {};
template <typename T>
struct dependent_member_base : decltype(make(T()))::type {
  using type = typename decltype(make(T()))::type;
};
template <typename T> using result = typename decltype(make(T()))::type;
template <typename T, int N = decltype(make(T()))::value> struct sized {
  T values[N];
};

template <typename T> int dependent(T t) {
  typename decltype(make(t))::type member = 1;
  typename decltype(make(t))::template pick<int> alias = 2;
  return member + alias + decltype(make(t))::value + decltype(make(t))::get() +
         decltype(make(t))::template make<int>();
}

template <typename T, typename = typename decltype(make(T()))::type>
int default_argument(T) {
  return 1;
}
template <typename T>
auto trailing(T t) -> typename decltype(make(t))::type {
  return t;
}

int main() {
  result<int> alias = 6;
  dependent_member_base<empty> member_base;
  static_cast<empty &>(member_base) = empty();
  return known() - 13 + dependent(1) - 15 + dependent_base<int>::value - 3 +
         alias - 6 + sizeof(sized<char>) - 3 + default_argument(1) - 1 +
         trailing(2) - 2;
}
