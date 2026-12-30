// Regions in templates whose variables have types that only the function around
// them can name: placeholders, local classes, and the names of friends.
#include <cstdio>
#include <vector>

template <typename T> T deduced(T x) {
  auto y = x + 1;
  auto *p = &x;
  const auto &r = x;
  auto &&u = x + 1;
  const auto c = x * 2;
#pragma omp parallel num_threads(1)
  {
    y += 1;
    *p += 1;
    x += r + u + c + y;
  }
  return x;
}

template <typename T> T computed(T x) {
  decltype(x + 1) y = x;
  decltype(auto) z = (x);
#pragma omp parallel num_threads(1)
  {
    y += 1;
    z += y;
  }
  return x;
}

template <typename T> T arrays(T x) {
  T a[3] = {x, x, x};
  auto p = a;
  auto(&r)[3] = a;
#pragma omp parallel num_threads(1)
  p[0] += r[1];
  return a[0];
}

template <typename T> T clauses(T x) {
  auto y = x + 1;
  T s = 0;
#pragma omp parallel num_threads(1) firstprivate(y) reduction(+ : s)
  s += ++y;
#pragma omp parallel num_threads(1) private(y) reduction(+ : s)
  {
    y = 1;
    s += y;
  }
#pragma omp parallel num_threads(1) reduction(+ : y)
  y += 1;
#pragma omp parallel
#pragma omp single
#pragma omp task
  s += y;
  return s + y;
}

template <typename T> T containers(const std::vector<T> &v) {
  auto it = v.begin();
  auto n = v.size();
  T s = T();
#pragma omp parallel for reduction(+ : s)
  for (std::size_t i = 0; i < n; ++i)
    s += v[i] + it[i];
  return s;
}

template <typename T> T closures(T x) {
  auto f = [x](T y) { return x + y; };
  T s = 0;
#pragma omp parallel num_threads(2)
#pragma omp critical
  s += f(1);
  return s / 2;
}

int ordinary(int x) {
  auto y = x + 1;
  auto f = [&](int z) { return z + y; };
#pragma omp parallel num_threads(1)
  y += f(1);
  return y;
}

template <typename T> T local_class(T x) {
  struct Pair {
    T a, b;
  };
  Pair p = {x, x};
#pragma omp parallel num_threads(1)
  {
    Pair q = p;
    p.a += q.b;
  }
#pragma omp parallel
#pragma omp single
#pragma omp task
  p.a += p.b;
  return p.a;
}

struct Ordinary {
  int f(int x) {
    struct Pair {
      int a, b;
    };
    Pair p = {x, x};
#pragma omp parallel num_threads(1)
    p.a += p.b;
    return p.a;
  }
};

template <typename T> struct Value {
  typedef T value;
  struct Input {
    T w;
  };
  enum { offset = 3 };
  value v;

  value members(Input x) {
    value s = 0;
    Input y = x;
#pragma omp parallel num_threads(1) reduction(+ : s)
    {
      value t = y.w;
      Input z = y;
      s += t + z.w + offset + x.w;
    }
    return s;
  }

  T others(Value other) {
    Value mine = other;
    Value *p = &mine;
    T s = 0;
#pragma omp parallel num_threads(1) reduction(+ : s)
    {
      Value third = mine;
      s += third.v + other.v + p->v;
    }
    return s;
  }

  friend Value operator+(Value a, const Value &b) {
#pragma omp parallel num_threads(1)
    a.v += b.v;
    return a;
  }

  friend T sum(Value f, int n) {
    T s = 0;
#pragma omp parallel for reduction(+ : s)
    for (int i = 0; i < n; i++)
      s += f.v;
    return s;
  }
};

int main() {
  std::printf("%d\n", deduced(4));
  std::printf("%d\n", computed(4));
  std::printf("%d\n", arrays(4));
  std::printf("%d\n", clauses(4));
  std::printf("%d\n", containers(std::vector<int>{1, 2, 3}));
  std::printf("%d\n", closures(4));
  std::printf("%d\n", ordinary(4));
  std::printf("%d\n", local_class(4));
  std::printf("%d\n", Ordinary().f(4));
  Value<int> value = {3};
  Value<int>::Input input = {2};
  std::printf("%d\n", value.members(input));
  std::printf("%d\n", value.others(value));
  std::printf("%d\n", (value + value).v);
  std::printf("%d\n", sum(value, 5));
  return 0;
}
