// Base classes that are written as a dependent decltype, or as a typedef or an
// alias template of one.
struct yes {
  int n = 1;
};
struct no {
  int n = 2;
};
template <typename T> yes pick(T *);
no pick(int);

template <typename T> struct direct : decltype(pick(T())) {
  int m = direct::n;
};
template <typename T> struct outer {
  using base = decltype(pick(T()));
  typedef const base qualified;
  struct from_alias : base {
    int m = base::n;
  };
  struct from_typedef : qualified {
    int m = from_typedef::n + 1;
  };
};

namespace library {
template <bool V> struct flag {
  static constexpr bool value = V;
};
template <bool V> struct enable {};
template <> struct enable<true> {
  using type = void;
};
template <typename...> using expand = flag<true>;
template <typename... P>
expand<typename enable<P::value>::type...> helper(int);
template <typename...> flag<false> helper(...);
template <typename... P> using all = decltype(helper<P...>(0));
template <typename T> struct small : flag<sizeof(T) < 3> {};
} // namespace library
template <typename A, typename B>
struct both : library::all<library::small<A>, library::small<B>> {};
template <typename A> struct holder {
  template <typename B>
  struct pair : private virtual library::all<library::small<A>>,
                public both<A, B> {
    using both<A, B>::value;
  };
};

int main() {
  int result = direct<int *>().m - 1 + direct<int>().m - 2;
  result += outer<int *>::from_alias().m - 1 + outer<int>::from_typedef().m - 3;
  result += both<char, short>::value - 1 + both<int, char>::value;
  result += holder<char>::pair<char>::value - 1;
  return result + holder<char>::pair<int>::value;
}
