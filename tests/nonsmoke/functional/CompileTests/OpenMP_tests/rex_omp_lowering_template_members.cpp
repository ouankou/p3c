// Member functions of class templates that are defined outside of their class.
// They can give the template parameters other names, and the outlined functions
// name the members of the class from outside.
#include <cstdio>

template <class T, int N> struct Renamed {
  struct Pair {
    T first, second;
  };
  enum class Mode { plain, twice };
  T x;
  static T scale(T value) { return value * N; }
  T run(T value, Pair pair, Mode mode);
  template <class U> T other(U value) const;
};
template <class A, int B>
A Renamed<A, B>::run(A value, Pair pair, Mode mode) {
  A result = 0;
#pragma omp parallel num_threads(2) shared(result, value, pair, mode)
#pragma omp single
  {
    Pair copy = pair;
    result = scale(value) + this->x + copy.second;
    if (mode == Mode::twice)
      result *= 2;
  }
  return result;
}
template <class A, int B>
template <class C>
A Renamed<A, B>::other(C value) const {
  A result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
  result = value + x + B;
  return result;
}
// A partial specialization
template <class T, int N> struct Renamed<T *, N> {
  T x;
  T run(T value);
};
template <class T, int N> T Renamed<T *, N>::run(T value) {
  T result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
  result = value + x + N;
  return result;
}

// All kinds of members
template <class T, int N> struct Members {
  typedef T value_type;
  using list_type = T[N];
  enum class Mode { plain, twice };
  enum { size = N };
  struct Inner {
    T x;
    int run(T value);
    template <class U> int other(U first, const T &second);
  };
  template <class U> struct Deep {
    U x;
    T y;
    T run(U value) const;
  };
  static T twice(T value) { return 2 * value; }
  static T base;
  Inner own;
  value_type run(value_type value, Inner inner, Deep<T> deep,
                 const Inner &reference, Mode mode);
};
template <class A, int B> A Members<A, B>::base = B + 1;
template <class A, int B>
typename Members<A, B>::value_type
Members<A, B>::run(value_type value, Inner inner, Deep<A> deep,
                   const Inner &reference, Mode mode) {
  value_type result = 0;
  list_type list = {};
#pragma omp parallel num_threads(2)                                            \
    shared(result, value, inner, deep, reference, mode, list)
#pragma omp single
#pragma omp task shared(result, inner, list)                                   \
    firstprivate(value, deep, reference, mode)
  {
    Inner copy = inner, other = this->own;
    Deep<A> deep_copy = deep;
    value_type value_copy = value;
    list_type list_copy = {1};
    list[0] = list_copy[0];
    result = copy.x + other.x + deep_copy.x + value_copy + reference.x +
             twice(3) + size + base + list[0] + (mode == Mode::twice) * 1000;
  }
  return result;
}

// Members of member classes
template <class A, int B> int Members<A, B>::Inner::run(A value) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
  {
    Inner copy = *this;
    result = value + x + B + copy.x + this->x;
  }
  return result;
}
template <class A, int B>
template <class V>
int Members<A, B>::Inner::other(V first, const A &second) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, first, second)
#pragma omp single
#pragma omp task shared(result) firstprivate(first, second)
  {
    typename Members<A, B>::template Deep<V> deep = {first, second};
    result = deep.x + deep.y + x;
  }
  return result;
}
template <class A, int B>
template <class V>
A Members<A, B>::Deep<V>::run(V value) const {
  A result = 0;
#pragma omp parallel num_threads(2) shared(result, value)
#pragma omp single
#pragma omp task shared(result) firstprivate(value)
  result = value + x + y + B;
  return result;
}

int main() {
  Renamed<int, 3> renamed = {4};
  Renamed<int *, 3> pointer = {5};
  std::printf("%d %d %d\n",
              renamed.run(1, {2, 3}, Renamed<int, 3>::Mode::twice),
              renamed.other(2L), pointer.run(6));
  Members<int, 3> members = {{1}};
  Members<int, 3>::Inner inner = {4};
  Members<long, 5>::Deep<short> deep = {1, 2};
  std::printf(
      "%d %d %d %ld\n",
      members.run(1, {10}, {100}, {20}, Members<int, 3>::Mode::twice),
      inner.run(1), inner.other(2L, 7), deep.run(3));
}
