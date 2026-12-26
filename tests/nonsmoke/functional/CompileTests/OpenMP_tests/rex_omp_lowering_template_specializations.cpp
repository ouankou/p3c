// An explicit specialization has a region of its own.
#include <cstdio>
#include <vector>

template <typename T> struct Sum {
  T run(const T *v, int n) {
    T s = 0;
#pragma omp parallel for reduction(+ : s)
    for (int i = 0; i < n; i++)
      s += v[i];
    return s;
  }
};
template <typename T> struct Sum<T *> {
  T run(T *const *v, int n) {
    T s = 0;
#pragma omp parallel for reduction(+ : s)
    for (int i = 0; i < n; i++)
      s += *v[i];
    return s;
  }
};
template <> struct Sum<char> {
  int run(const char *v, int n) {
    int s = 0;
#pragma omp parallel for reduction(+ : s)
    for (int i = 0; i < n; i++)
      s += v[i] - 'a';
    return s;
  }
};
template <template <typename, typename> class C, typename T>
T total(const C<T, std::allocator<T>> &c) {
  T s = 0;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < (int)c.size(); i++)
    s += c[i];
  return s;
}
template <typename T> T pick(T a) {
  T b = 0;
#pragma omp parallel
#pragma omp single
  b = a;
  return b;
}
template <> int pick<int>(int a) {
  int b = 0;
#pragma omp parallel
#pragma omp single
  b = a + 100;
  return b;
}
namespace {
template <typename T> T hidden(T a) {
  T b = 0;
#pragma omp parallel
#pragma omp critical
  b = a;
  return b;
}
} // namespace
static void classes() {
  int v[5] = {1, 2, 3, 4, 5};
  int *p[5] = {v, v + 1, v + 2, v + 3, v + 4};
  std::vector<double> d(4, 1.5);
  printf("%d %d %d %g\n", Sum<int>().run(v, 5), Sum<int *>().run(p, 5),
         Sum<char>().run("abc", 3), total(d));
  printf("%g %d %d\n", pick(1.5), pick(3), hidden(8));
}

template <typename T> class Box {
  T value;

public:
  Box(T v) : value(v) {}
  T run(int n);
  template <typename U> U as(int n);
};
template <typename T> T Box<T>::run(int n) {
  T s = 0;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < n; i++)
    s += value;
  return s;
}
template <> int Box<int>::run(int n) {
  int s = 1;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < n; i++)
    s += 2 * value;
  return s;
}
template <typename T> template <typename U> U Box<T>::as(int n) {
  U s = 0;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < n; i++)
    s += (U)value;
  return s;
}
template <> template <> long Box<double>::as<long>(int n) {
  long s = 5;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < n; i++)
    s += (long)value;
  return s;
}
template <typename T, int N> int count(const T (&)[N]) {
  int s = 0;
#pragma omp parallel for reduction(+ : s) num_threads(N)
  for (int i = 0; i < N; i++)
    s++;
  return s;
}
template <> int count<char, 3>(const char (&text)[3]) {
  int s = 0;
#pragma omp parallel for reduction(+ : s)
  for (int i = 0; i < 3; i++)
    s += text[i] != 0;
  return -s;
}
static void members() {
  Box<double> d(1.5);
  Box<int> i(3);
  printf("%g %d %d %ld\n", d.run(4), i.run(4), d.as<int>(3), d.as<long>(3));
  int a[5];
  printf("%d %d %d\n", count(a), count("ab"), count("abc"));
}

int main() {
  classes();
  members();
  return 0;
}
