// A concept with its arguments is a value of type bool: it can be a template
// argument, an operand and an initializer.

template <bool B, class A, class C> struct choose {
  using type = A;
};
template <class A, class C> struct choose<false, A, C> {
  using type = C;
};
template <bool B, class A, class C> using pick = typename choose<B, A, C>::type;

template <bool B> struct flag {
  static constexpr int value = B;
};

namespace checks {
template <class T>
concept small = sizeof(T) <= 4;
template <class T, class U>
concept same_size = sizeof(T) == sizeof(U);
} // namespace checks

template <class T> struct view {
  class iterator {
  public:
    using kind = pick<checks::small<T>, char,
                      pick<checks::same_size<T, long>, short, int>>;
    kind k = 1;
    T *at;
    int size() const { return sizeof(kind) + flag<checks::small<T>>::value; }
  };
  T data[2];
  iterator begin() { return iterator{1, data}; }
  using self = pick<checks::same_size<T, T>, iterator, void>;
};

choose<checks::small<long>, char, int>::type number = 1;
flag<!checks::small<long>> negated;
flag<checks::small<char> && checks::same_size<int, unsigned>> both;
constexpr bool initialized = checks::small<short>;

template <class T> int count() {
  auto is_small = checks::small<T>;
  return is_small + (checks::same_size<T, char> ? 2 : 0);
}

int main() {
  view<int> v{{1, 2}};
  view<long> w{{1, 2}};
  auto i = v.begin();
  decltype(w)::self j = w.begin();
  return i.size() - 2 + j.size() - 2 + *i.at - 1 + sizeof(number) - 4 +
         negated.value - 1 + both.value - 1 + initialized - 1 + count<char>() -
         3 + count<long>();
}
