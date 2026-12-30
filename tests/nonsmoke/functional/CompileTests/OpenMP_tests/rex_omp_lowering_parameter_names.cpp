/* A member function that is defined outside of its class template can have
   other names for the template parameters. The types of a region's private
   copies and of the outlined function's parameters use the function's names. */
#include <cstdio>

template <class T> struct box {
  T x;
};
template <class T, int N> struct row {
  T v[N];
};

template <class A, int M> struct user {
  typedef box<A> item;
  struct inner {
    A z;
  };
  A keep;

  int values(item i, inner n, user u, A a[2], box<A> b[2]);
  int references(const box<A> &h, box<A> &&m, box<A> *p,
                 const box<box<A> > c);
  int arrays(int (&d)[M], A (&e)[M][M + 1], const A (&f)[M]);
  int clauses(box<A> h, row<A, M + 1> r);
  template <class B> struct deep {
    int run(box<A> a, box<B> b);
  };
};

template <class C, int K>
int user<C, K>::values(item i, inner n, user u, C a[2], box<C> b[2]) {
  int s = 0;
#pragma omp parallel for num_threads(2) firstprivate(i, n, u, a, b)            \
    reduction(+ : s)
  for (int k = 0; k < 4; ++k)
    s += i.x + n.z + u.keep + a[1] + b[1].x;
  return s;
}

template <class C, int K>
int user<C, K>::references(const box<C> &h, box<C> &&m, box<C> *p,
                           const box<box<C> > c) {
  int s = 0;
#pragma omp parallel for num_threads(2) firstprivate(h, m, p, c)               \
    reduction(+ : s)
  for (int k = 0; k < 4; ++k)
    s += h.x + m.x + p->x + c.x.x;
  return s;
}

template <class C, int K>
int user<C, K>::arrays(int (&d)[K], C (&e)[K][K + 1], const C (&f)[K]) {
  int s = 0;
#pragma omp parallel num_threads(2) firstprivate(d, e, f) reduction(+ : s)
  s += d[K - 1] + e[K - 1][K] + f[1];
#pragma omp parallel num_threads(2) reduction(+ : s)
  s += d[0];
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(e) shared(s)
  s += e[0][0] + f[0];
  return s;
}

template <class C, int K>
int user<C, K>::clauses(box<C> h, row<C, K + 1> r) {
  int s = 0, t = 0;
#pragma omp parallel num_threads(2) private(h) firstprivate(r)
  {
    h.x = 2;
    r.v[K] += 1;
#pragma omp atomic
    s += h.x + r.v[K];
  }
#pragma omp parallel for lastprivate(h)
  for (int k = 0; k < 5; ++k)
    h.x = k;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp taskloop firstprivate(r) reduction(+ : t)
  for (int k = 0; k < 5; ++k)
    t += r.v[0] + k;
  return s + h.x + t;
}

template <class X, int K>
template <class Y>
int user<X, K>::deep<Y>::run(box<X> a, box<Y> b) {
  int s = 0;
#pragma omp parallel for num_threads(2) firstprivate(a, b) reduction(+ : s)
  for (int k = 0; k < 4; ++k)
    s += a.x + b.x;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(a, b) shared(s)
  s += a.x * b.x;
  return s;
}

// A function that is declared with other names first
template <class A> int later(box<A> v, int n);
template <class Q> int later(box<Q> v, int n) {
#pragma omp parallel for firstprivate(v) lastprivate(n)
  for (int k = 0; k < 4; ++k)
    n = v.x + k;
  return n;
}

int main() {
  user<int, 2> u = {3};
  user<int, 2>::inner n = {4};
  user<int, 2>::deep<long> d;
  box<int> one = {5}, two[2] = {{1}, {2}};
  box<box<int> > nested = {{4}};
  box<long> other = {5};
  int a[2] = {1, 2}, e[2][3] = {{1, 2, 3}, {4, 5, 6}};
  row<int, 3> r = {{1, 2, 3}};
  std::printf("%d\n", u.values(one, n, u, a, two));
  std::printf("%d\n", u.references(one, box<int>{2}, &two[1], nested));
  std::printf("%d\n", u.arrays(a, e, a));
  std::printf("%d\n", u.clauses(one, r));
  std::printf("%d\n", d.run(one, other));
  std::printf("%d\n", later(one, 0));
  return 0;
}
