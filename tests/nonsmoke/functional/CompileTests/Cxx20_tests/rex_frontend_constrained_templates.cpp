// Class templates, friends and constructors with constraints.

template <typename T> concept small = sizeof(T) <= 8;
template <typename T, typename U> concept pairs = sizeof(T) == sizeof(U);
template <typename T, typename U> concept different = !__is_same(T, U);
template <typename T> T &&value() noexcept;
template <typename T, typename U>
concept converts = requires { static_cast<U>(value<T>()); };

// Every declaration of a class template repeats its constraints.
template <typename T> requires small<T> struct record;
template <typename T> requires small<T> struct record;
template <typename T> requires small<T> struct record {
  T t;
};
template <typename T> requires small<T> struct record;
template <typename T, typename U> struct choice {
  static const int number = 0;
};
template <typename T, typename U> requires small<U> struct choice<T *, U>;
template <typename T, typename U> requires small<U> struct choice<T *, U> {
  static const int number = 1;
};
template <typename T> requires small<T> struct choice<T, int> {
  static const int number = 2;
};
struct outer {
  template <typename T> requires small<T> struct inner;
  template <typename T> requires small<T> struct inner {
    T t;
  };
  template <typename T> requires small<T> struct later;
};
template <typename T> requires small<T> struct outer::later {
  T t;
};

// A template that is its own friend.
template <small T, pairs<T> U> class shorthand {
  T value;
  template <small T2, pairs<T2> U2> friend class shorthand;

public:
  shorthand(T v) : value(v) {}
  template <typename T2, typename U2> int add(shorthand<T2, U2> other) {
    return value + other.value;
  }
};
template <typename T, typename U> requires pairs<U, T> class clause {
  T value;
  template <typename T2, typename U2> requires pairs<U2, T2> friend class clause;

public:
  clause(T v) : value(v) {}
  template <typename T2, typename U2> int add(clause<T2, U2> other) {
    return value + other.value;
  }
};

// A constraint that calls overloaded members of the class.
template <typename R> requires(sizeof(R) > 0) class view {
  R *r;
  static void bind(R &);
  static void bind(R &&) = delete;

public:
  template <different<view> T>
  requires converts<T, R &> && requires { bind(value<T>()); }
  constexpr view(T &&t) noexcept(noexcept(static_cast<R &>(value<T>())))
      : r(&static_cast<R &>(static_cast<T &&>(t))) {}
  constexpr R &base() const { return *r; }
};
template <typename R> view(R &) -> view<R>;

// Requires expressions as template arguments.
template <bool> struct conditional {
  template <typename T, typename> using type = T;
};
template <> struct conditional<false> {
  template <typename, typename T> using type = T;
};
template <bool C, typename T, typename U>
using conditional_t = typename conditional<C>::template type<T, U>;
struct yes {
  typedef int type;
  static const int value = 1;
};
struct no {
  typedef char type;
  static const int value = 2;
};
template <typename F, typename Op>
using guide_t = typename conditional_t<
    requires(F &f) { (void)f.operator(); }, yes, no>::type;
template <typename F> int guide(F f) {
  return conditional_t<requires(F &g, int n) { g(n); }, yes, no>::value;
}
struct one {
  int operator()(int) { return 0; }
};
struct two {
  int member;
};

// Concepts that are needed ahead of the templates that use them.
template <typename S, typename I>
concept ends = requires(const I &i, const S &s) { i == s; };
template <typename I, ends<I> S> int count(I first, S last) {
  int n = 0;
  for (; !(first == last); ++first)
    ++n;
  return n;
}
template <typename I, ends<I> S = I> struct range {
  I first;
  S last;
  bool empty() const requires ends<S, I> { return first == last; }
};

// The definition has other parameter names than the first declaration.
template <typename I, ends<I> S> constexpr int distance(I b, S last);
template <typename I, ends<I> S>
constexpr int measure(I first, S last, auto &sum) {
  int n = distance(first, last);
  sum += n;
  return n;
}
template <typename I, ends<I> S>
constexpr int distance(I begin, S last_input) {
  S last = begin == last_input ? begin : last_input;
  return last - begin;
}
constexpr int twice(const char *text) {
  int sum = 0;
  return measure(text, text + 3, sum) + sum;
}

int main() {
  record<int> r{1};
  outer::inner<int> i{1};
  outer::later<int> l{1};
  if (r.t + i.t + l.t + choice<int *, char>::number +
          choice<char, int>::number !=
      6)
    return 1;
  shorthand<int, float> a(1);
  shorthand<float, int> b(2);
  clause<int, float> c(1);
  clause<float, int> d(2);
  if (a.add(b) != 3 || c.add(d) != 3)
    return 2;
  int n = 3;
  view v(n);
  view<int> w(n);
  if (&v.base() != &w.base())
    return 3;
  if (guide(one()) != 1 || guide(two()) != 2 || sizeof(guide_t<two, int>) != 1)
    return 4;
  range<int, long> e{1, 4};
  if (e.empty() || count(e.first, e.last) != 3)
    return 5;
  constexpr int six = twice("abc");
  if (six != 6)
    return 6;
  return 0;
}
