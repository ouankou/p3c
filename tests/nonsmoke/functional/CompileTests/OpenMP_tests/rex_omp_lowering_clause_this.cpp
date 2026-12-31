// Clauses can use members of the object whose class is a template.
#include <cstdio>
template <typename T, int N> struct loops {
  T limit;
  int chunk(int n) const { return n; }
  int chunk(long) const { return 1; }
  int run(T n) {
    int sum = 0;
#pragma omp parallel for schedule(static, this->limit) reduction(+ : sum)
    for (int i = 0; i < this->limit; ++i)
      sum += this->limit;
#pragma omp parallel for schedule(static, this->chunk(n)) reduction(+ : sum)
    for (int i = 0; i < this->limit; ++i)
      sum += this->chunk(n);
#pragma omp parallel for schedule(static, chunk(n)) reduction(+ : sum)
    for (int i = 0; i < limit; ++i)
      sum += chunk(n);
    return sum;
  }
};
template <typename T> struct loops<T *, 4> {
  int limit;
  int chunk(int n) const { return n; }
  int chunk(long) const { return 1; }
  int run(T n) const {
    int sum = 0;
#pragma omp parallel for schedule(static, this->limit) reduction(+ : sum)
    for (int i = 0; i < this->limit; ++i)
      sum += this->limit;
#pragma omp parallel for schedule(static, this->chunk(n)) reduction(+ : sum)
    for (int i = 0; i < this->limit; ++i)
      sum += this->chunk(n);
#pragma omp parallel for schedule(static, chunk(3)) if (this->chunk(1L) == 1)  \
    reduction(+ : sum)
    for (int i = 0; i < limit; ++i)
      sum += chunk(n);
    return sum;
  }
};
template <typename... Ts> struct pack {
  int limit;
  int run();
};
template <typename... Us> int pack<Us...>::run() {
  int sum = 0;
#pragma omp parallel for schedule(static, this->limit) reduction(+ : sum)
  for (int i = 0; i < this->limit; ++i)
    sum += this->limit;
  return sum;
}
template <typename T> struct outer {
  template <typename U> struct inner {
    T limit;
    int run() {
      int sum = 0;
#pragma omp parallel for schedule(static, this->limit) reduction(+ : sum)
      for (int i = 0; i < this->limit; ++i)
        sum += this->limit;
      return sum;
    }
  };
};
template <template <typename> class C> struct uses {
  int limit;
  int run() {
    int sum = 0;
#pragma omp parallel for schedule(static, this->limit) reduction(+ : sum)
    for (int i = 0; i < this->limit; ++i)
      sum += this->limit;
    return sum;
  }
};
int main() {
  loops<int, 2> a{5};
  loops<int *, 4> b{6};
  pack<int, long> c{3};
  outer<int>::inner<long> d{4};
  uses<outer> e{2};
  std::printf("%d %d %d %d %d\n", a.run(2), b.run(3), c.run(), d.run(),
              e.run());
}
