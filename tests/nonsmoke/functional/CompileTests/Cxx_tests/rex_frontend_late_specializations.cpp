// Specializations that the source defines after their first use, and outside of
// their class or namespace.
template <typename T> class later;
typedef later<int> named;
template <typename T> struct box {
  friend class later<T>;
  T v;
};
template <> struct box<int> {
  friend class later<int>;
  later<int> make() noexcept;
  static int size(const later<int> &);
  int v = 5;
};
struct user {
  friend class later<char>;
  later<char> *p;
  named *q;
};
template <> class later<int> {
  int n;

public:
  constexpr later() : n(0) {}
  later(box<int> &&b) noexcept : n(b.v) {}
  later(const later &) = default;
  int get() const { return n; }
  static int count;
  struct part {
    int k = 2;
  } p;
  enum { limit = 7 };
  template <typename U> int plus(U u) const { return n + int(u); }
};
int later<int>::count = 3;
template <> class later<char> {
public:
  char c = 'x';
  int get() const { return c; }
};
later<int> box<int>::make() noexcept {
  return later<int>(static_cast<box &&>(*this));
}
int box<int>::size(const later<int> &l) {
  return l.get() + l.p.k + later<int>::limit + l.plus(1L);
}

namespace lib {
struct base {
  struct result_base {
    int n = 0;
  };
  template <typename R> struct result;
  template <typename R> struct plain : result_base {
    R r;
  };
  template <typename R> static result<R> *make() { return nullptr; }
  struct inner;
};
template <typename R> struct promise {
  base::result<R> *r;
  promise() : r(base::make<R>()) {}
};
inline bool early() {
  promise<void> p;
  promise<int &> q;
  promise<int> i;
  return p.r == nullptr && q.r == nullptr && i.r == nullptr;
}
template <typename R> struct base::result : base::result_base {
  R v;
};
template <typename R> struct base::result<R &> : base::result_base {
  R *v;
};
template <> struct base::result<void> : base::result_base {
  int late() const { return n; }
};
template <> struct base::plain<char> : base::result_base {
  int late() const { return n + 1; }
};
struct base::inner {
  int k;
};

namespace in {
template <typename R> struct trait {
  static constexpr int n = 0;
};
struct holder {
  template <typename R> struct trait;
};
} // namespace in
template <typename R> struct in::trait<R &> {
  static constexpr int n = 1;
};
template <typename R> struct in::holder::trait {
  static constexpr int n = 2;
};
} // namespace lib

template <typename R> struct lib::in::trait<R *> {
  static constexpr int n = 3;
};
template <typename R> struct lib::in::holder::trait<R &> {
  static constexpr int n = 4;
};
template <typename R> struct lib::in::holder::trait<R *> {
  static constexpr int n = 5;
};
template <> struct lib::in::trait<char> {
  static constexpr int n = 6;
};

template <typename A> struct outer {
  template <typename R> struct trait {
    static constexpr int n = 0;
  };
  template <typename R, int N> struct sized;
};
template <typename A> template <typename R> struct outer<A>::trait<R *> {
  static constexpr int n = 1;
};
template <typename A> template <typename R> struct outer<A>::sized<R, 3> {
  static constexpr int n = 3;
  R r;
};

int main() {
  box<int> b;
  named l = b.make();
  user u;
  later<char> c;
  u.p = &c;
  u.q = &l;
  if (l.get() != 5 || box<int>::size(l) != 20 || later<int>::count != 3 ||
      u.p->get() != 'x' || u.q->plus(-5) != 0)
    return 1;
  lib::base::result<void> r;
  lib::base::plain<char> p;
  if (!lib::early() || r.late() != 0 || p.late() != 1)
    return 2;
  using namespace lib::in;
  if (trait<int>::n != 0 || trait<int &>::n != 1 || trait<int *>::n != 3 ||
      trait<char>::n != 6)
    return 3;
  if (holder::trait<int>::n != 2 || holder::trait<int &>::n != 4 ||
      holder::trait<int *>::n != 5)
    return 4;
  if (outer<int>::trait<int>::n != 0 || outer<int>::trait<int *>::n != 1 ||
      outer<int>::sized<char, 3>{'a'}.r != 'a')
    return 5;
  return 0;
}
