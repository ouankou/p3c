/* Functions with template template parameters, whose headers have other names
   for them than the class or the first declaration. */
#include <cstdio>

template <class T> struct box {
  T x;
  T get() const { return x; }
};
template <class T> struct twice {
  T x;
  T get() const { return 2 * x; }
};
template <template <class> class X, class T = int> struct holder {
  X<T> x;
};

template <template <class> class A> struct user {
  holder<A> own;
  int sum(int n) const;
  template <template <class> class B>
  int both(int n, const holder<B> &other) const;
};

template <template <class> class C> int user<C>::sum(int n) const {
  int s = 0;
#pragma omp parallel for reduction(+ : s) num_threads(2)
  for (int i = 0; i < n; ++i) {
    holder<C> k = own;
    k.x.x += i;
    s += k.x.get();
  }
  return s;
}

template <template <class> class D>
template <template <class> class E>
int user<D>::both(int n, const holder<E> &other) const {
  int s = 0;
#pragma omp parallel for reduction(+ : s) num_threads(2)
  for (int i = 0; i < n; ++i) {
    holder<D> a = own;
    holder<E> b = other;
    s += a.x.get() * 10 + b.x.get();
  }
  return s;
}

template <template <class> class A, class T> int task(int n);
template <template <class> class F, class U> int task(int n) {
  int s = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  for (int i = 0; i < n; ++i)
#pragma omp task shared(s) firstprivate(i)
  {
    holder<F, U> k = {{static_cast<U>(i)}};
#pragma omp atomic
    s += static_cast<int>(k.x.get());
  }
  return s;
}

int main() {
  user<box> one = {{{3}}};
  user<twice> two = {{{4}}};
  std::printf("%d %d\n", one.sum(4), two.sum(4));
  std::printf("%d %d\n", one.both(4, two.own), two.both(4, one.own));
  std::printf("%d %d\n", task<box, long>(5), task<twice, short>(5));
  return 0;
}
