// Parameters whose type is an alias template of members or expressions.

template <bool C, typename T> struct maybe {
  typedef const T type;
};
template <typename T> struct maybe<false, T> {
  typedef T type;
};
template <bool C, typename T> using maybe_const = typename maybe<C, T>::type;
template <typename T> T &value();
template <typename V> using iterator_t = decltype(value<V &>().begin());
template <typename V> using type_t = decltype(value<V &>());

struct box {
  int numbers[2];
  int *begin() { return numbers; }
  const int *begin() const { return numbers + 1; }
};

template <typename V> class taker {
public:
  template <bool C> using iterator = iterator_t<maybe_const<C, V>>;
  template <bool C> using type = type_t<maybe_const<C, V>>;
  template <bool C> struct sentinel {
    V *base;
    bool equals(const iterator<C> &i) { return i == base->numbers + C; }
    bool same(type<C> t) { return &t == base; }
  };
  bool begins(const decltype(value<maybe_const<true, V>>()) v) {
    return v.begin() == v.numbers + 1;
  }
};

// Two templates with the same dependent expression, which the first one writes
// with a typedef of its own.
template <typename W> struct mapper {
  using base = W;
  template <bool D> struct sentinel {
    using nested = maybe_const<D, W>;
    iterator_t<nested> last;
  };
  decltype(value<base &>().begin()) first;
};
template <typename V> struct walker {
  bool starts(const decltype(value<V &>().begin()) &i) { return i == first; }
  template <bool C> using iterator = iterator_t<maybe_const<C, V>>;
  template <bool C> struct sentinel {
    int count;
    friend bool operator==(const iterator<C> &i, const sentinel &s) {
      return *i == s.count;
    }
  };
  decltype(value<V &>().begin()) first;
};

int main() {
  box b = {{1, 2}};
  const box &c = b;
  taker<box>::sentinel<false> s{&b};
  taker<box>::sentinel<true> t{&b};
  if (!s.equals(b.begin()) || !t.equals(c.begin()))
    return 1;
  if (!s.same(b) || !t.same(c) || !taker<box>().begins(b))
    return 2;
  mapper<box> m = {b.begin()};
  walker<box> w = {b.begin()};
  mapper<box>::sentinel<true> l = {c.begin()};
  walker<box>::sentinel<true> e = {2};
  if (!w.starts(m.first) || !(l.last == e))
    return 3;
  return 0;
}
