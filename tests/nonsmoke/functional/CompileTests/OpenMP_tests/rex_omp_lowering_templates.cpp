// Regions in function templates and in members of class templates.
#include <cstdio>
#include <omp.h>
#include <vector>

namespace ns {
template <typename T, int N> class Sum {
  T values[N];
  T scale;

public:
  Sum(T s) : scale(s) {
    for (int i = 0; i < N; i++)
      values[i] = i;
  }
  T total() const {
    T sum = 0;
#pragma omp parallel for reduction(+ : sum) num_threads(3)
    for (int i = 0; i < N; i++)
      sum += values[i] * scale;
    return sum;
  }
  T outside(int n);
  static T fixed(T a) {
    T best = 0;
#pragma omp parallel
#pragma omp critical
    if (a > best)
      best = a;
    return best;
  }
};
template <typename T, int N> T Sum<T, N>::outside(int n) {
  T sum = 0;
#pragma omp parallel
  {
#pragma omp for reduction(+ : sum)
    for (int i = 0; i < n; i++)
      sum += values[i] + this->scale;
  }
  return sum;
}
} // namespace ns
template <typename T> struct Outer {
  T base;
  struct Inner {
    T extra;
    T get(T a) {
      T r = 0;
#pragma omp parallel for reduction(+ : r)
      for (int i = 0; i < 4; i++)
        r += a + extra;
      return r;
    }
  };
  template <typename U> U convert(U u) {
    U r = 0;
#pragma omp parallel for reduction(+ : r)
    for (int i = 0; i < 4; i++)
      r += u + base;
    return r;
  }
};
static void classes() {
  ns::Sum<int, 10> a(3);
  ns::Sum<double, 6> b(0.5);
  printf("%d %d %d\n", a.total(), a.outside(5), a.fixed(9));
  printf("%g %g %g\n", b.total(), b.outside(5), ns::Sum<double, 6>::fixed(9.5));
  Outer<int>::Inner c = {4};
  Outer<int> d = {2};
  printf("%d %g\n", c.get(3), d.convert(1.5));
}

template <typename T, int N> T g(T t, bool parallel) {
  T s = 0;
#pragma omp parallel if (parallel) reduction(+ : s)
  s += t * N;
  return s;
}
template <typename T> T sections(T a) {
  T x = 0, y = 0;
#pragma omp parallel num_threads(2)
  {
#pragma omp sections
    {
#pragma omp section
      x = a;
#pragma omp section
      y = a + 1;
    }
#pragma omp single
    x++;
#pragma omp critical
    y++;
  }
  return x * y;
}
static void functions() {
  printf("%d %g\n", g<int, 3>(2, false), g<double, 5>(1.5, true));
  printf("%d %g\n", sections(3), sections(2.5));
}

template <typename C> typename C::value_type sum(const C &values) {
  typename C::value_type total = 0;
#pragma omp parallel for reduction(+ : total)
  for (int i = 0; i < (int)values.size(); i++) {
    typename C::value_type value = values[i];
    total += value;
  }
  return total;
}
template <typename T> struct Box {
  std::vector<T> items;
  void fill(int n) {
    items.resize(n);
#pragma omp parallel for
    for (int i = 0; i < n; i++)
      items[i] = T(i);
  }
};
template <typename... Ts> int count(Ts... values) {
  int n = 0;
#pragma omp parallel num_threads(2)
#pragma omp atomic
  n += sizeof...(Ts);
  return n;
}
static void dependent_types() {
  Box<double> box;
  box.fill(10);
  std::vector<int> v(5, 3);
  printf("%g %d %d\n", sum(box.items), sum(v), count(1, 2.5, 'c'));
}

int main() {
  classes();
  functions();
  dependent_types();
  return 0;
}
