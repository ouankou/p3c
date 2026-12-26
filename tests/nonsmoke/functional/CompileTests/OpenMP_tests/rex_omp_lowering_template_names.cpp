// Outside of its template, a member is known by its qualified name.
#include <cstdio>

template <typename T, int N = 4> struct Grid {
  enum Kind { zero, one, two };
  typedef T value_type;
  using pointer = T *;
  static const int size = N;
  static T bias;
  T cells[N];
  static T twice(T v) { return v + v; }
  T shifted(T v) const { return v + bias; }
  template <typename U> T cast(U u) const { return T(u); }
  T run() {
    value_type total = 0;
#pragma omp parallel for reduction(+ : total)
    for (int i = 0; i < size; i++) {
      value_type cell = cells[i];
      pointer p = &cell;
      Kind k = i % 2 ? one : two;
      total += twice(*p) + shifted(cell) + cast(i) + (k == one ? 1 : 0);
    }
    return total;
  }
};
template <typename T, int N> T Grid<T, N>::bias = 3;
static void members() {
  Grid<int> a;
  Grid<double, 6> b;
  for (int i = 0; i < 4; i++)
    a.cells[i] = i;
  for (int i = 0; i < 6; i++)
    b.cells[i] = i * 0.5;
  printf("%d %g\n", a.run(), b.run());
}

template <typename T, int N> struct Box {
  enum class Color : int { red = 1, green = 2 };
  struct Inner {
    T v;
    static T triple(T x) { return x * 3; }
    enum Mode { off, on };
  };
  T data[N];
  static T pick(T a) { return a; }
  static T pick(T a, T b) { return a > b ? a : b; }
  template <typename U> static T conv(U u) { return T(u); }
  T add(T a) const { return a + data[0]; }
  T add(T a, T b) const { return a + b + data[0]; }
  T run() {
    T total = 0;
#pragma omp parallel for reduction(+ : total)
    for (int i = 0; i < N; i++) {
      Color c = i % 2 ? Color::red : Color::green;
      typename Inner::Mode m = i % 3 ? Inner::on : Inner::off;
      Inner in{data[i]};
      total += pick(in.v) + pick(in.v, T(2)) + conv<int>(i) + conv(i) +
               Inner::triple(in.v);
      total += add(in.v) + add(in.v, T(1)) + (c == Color::red ? 1 : 0) +
               (m == Inner::on ? 5 : 0);
    }
    return total;
  }
};
static void overloads() {
  Box<int, 6> a;
  Box<double, 5> b;
  for (int i = 0; i < 6; i++)
    a.data[i] = i;
  for (int i = 0; i < 5; i++)
    b.data[i] = i * 0.5;
  printf("%d %g\n", a.run(), b.run());
}

namespace util {
template <typename T> struct Pair {
  T a, b;
};
template <typename T> using Duo = Pair<T>;
template <typename T> T sum(int n) {
  T s = 0;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < n; i++) {
    Duo<T> d = {T(i), T(1)};
    Pair<T> p = {d.b, d.a};
    s += d.a + p.b;
  }
  return s;
}
} // namespace util
template <typename T> struct Holder {
  template <typename U> struct Cell {
    U u;
    T t;
  };
  template <typename U> using Ref = Cell<U>;
  T run(int n) {
    T s = 0;
#pragma omp parallel for reduction(+ : s)
    for (int i = 0; i < n; i++) {
      Cell<int> c = {i, T(i)};
      Ref<long> r = {i, T(1)};
      s += c.u + c.t + T(r.u) + r.t;
    }
    return s;
  }
};
static void aliases() {
  Holder<float> h;
  printf("%d %g %g\n", util::sum<int>(10), util::sum<double>(7), h.run(9));
}

namespace util {
template <typename A, typename B> struct Two {
  A a;
  B b;
};
template <typename A> using Same = Two<A, A>;
template <typename Q> long size(Q v) {
  long s = 0;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < 6; i++) {
    Two<Q *, int> t = {&v, i};
    Same<Q *> u = {&v, t.a};
    Two<Two<Q, char>, long> n = {{v, 1}, i};
    s += sizeof(t) + *u.b + n.b + sizeof(Two<Q, Two<Q, Q>>) + sizeof(n.a);
  }
  return s;
}
} // namespace util
template <typename T> struct List {
  T head;
  List<T *> *next;
  long run() {
    long s = 0;
#pragma omp parallel for reduction(+ : s)
    for (int i = 0; i < 5; i++) {
      List<T> self = *this;
      List<T *> other = {&self.head, nullptr};
      List copy = self;
      s += *other.head + copy.head + sizeof(List<char>) + i;
    }
    return s;
  }
};
static void arguments() {
  List<short> l = {4, nullptr};
  printf("%ld %ld %ld\n", util::size<int>(3), util::size<char>(2), l.run());
}

int main() {
  members();
  overloads();
  aliases();
  arguments();
  return 0;
}
