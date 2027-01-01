// Names in clauses that have template arguments, mostly of instances that
// nothing but directives uses.  The global constants have the names of the
// parameters, so the output gives other numbers if it has these instead.
#include <cstdio>
#include <omp.h>

constexpr int N = 1, M = 1;
using T = char;

template <int N> struct Box {
  static constexpr int threads = N;
  static constexpr bool is_big = N > 2;
  enum { value = N };
  using bytes = char[N];
  static constexpr int sum(int other) { return N + other; }
  template <int M> static constexpr int add(int other) { return N + M + other; }
  template <int M> struct Inner {
    static constexpr int sum = N + M;
  };

  int run() const;
};
template <> struct Box<9> {
  static constexpr int threads = 2;
};
template <int N, int M> struct Pair {
  static constexpr int threads = 1;
};
template <int N> struct Pair<N, 1> {
  static constexpr int threads = N;
};
template <int N = 3> struct Default {
  static constexpr int threads = N;
};
template <class T> struct Holder {
  using type = T;
  static constexpr int size = sizeof(T);
  template <class U> struct Inner {
    static constexpr int size = sizeof(T) + sizeof(U);
    template <int M> static constexpr int add() { return size + M; }
    using type = char[sizeof(U) + 1];
  };
};
template <int N> using Alias = Box<N>;
template <int N> using Bytes = char[N];
using Three = Box<3>;
typedef const Box<4> Four;
using Number = Holder<int>;
template <int N> constexpr int number = N;
template <class T> constexpr T same(T value) { return value; }
template <int N> constexpr int plus(int other) { return N + other; }
template <class T> constexpr int size() { return sizeof(T); }
namespace space {
template <int N> struct Box {
  static constexpr int threads = N + 1;
};
} // namespace space

int failures = 0;

void check(const char *name, int count, int expected) {
  if (count != expected) {
    std::printf("%s: %d instead of %d\n", name, count, expected);
    ++failures;
  }
}

template <int N> int Box<N>::run() const {
  int count = 0;
#pragma omp parallel num_threads(Box<3>::threads) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(Box<N>::threads) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(Box<N + 2>::threads) reduction(+ : count)
  count += 100;
  return count;
}

template <class T, int K> int runTemplate(int n) {
  int count = 0;
#pragma omp parallel num_threads(Box<K>::threads) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(Box<K>::template Inner<1>::sum)               \
    reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(                                              \
        Holder<T>::template Inner<char>::template add<K>())                    \
    reduction(+ : count)
  count += 100;
#pragma omp parallel num_threads(sizeof(                                       \
        typename Holder<T>::template Inner<char>::type)) reduction(+ : count)
  count += 1000;
#pragma omp parallel num_threads(Box<sizeof(T) + 2>::sum(                      \
        n)) if (Box<K + 1>::is_big) reduction(+ : count)
  count += 10000;
#pragma omp parallel num_threads(Alias<K>::threads + Pair<K, 1>::threads)      \
    reduction(+ : count)
  count += 100000;
  return count;
}

int main() {
  omp_set_max_active_levels(2);
  int count = 0, n = 2;
#pragma omp parallel num_threads(Box<3>::threads) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(Box<4>::value) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(Box<2>::sum(n)) reduction(+ : count)
  count += 100;
#pragma omp parallel num_threads(Box<1>::add<1>(1)) reduction(+ : count)
  count += 1000;
#pragma omp parallel num_threads(Box<3>::Inner<2>::sum) reduction(+ : count)
  count += 10000;
  check("members", count, 53443);

  count = 0;
#pragma omp parallel num_threads(Box<9>::threads) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(Pair<3, 1>::threads) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(Default<>::threads) reduction(+ : count)
  count += 100;
#pragma omp parallel num_threads(space::Box<3>::threads) reduction(+ : count)
  count += 1000;
  check("templates", count, 4332);

  count = 0;
#pragma omp parallel num_threads(Alias<3>::threads) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(Three::threads) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(Four::threads) reduction(+ : count)
  count += 100;
#pragma omp parallel num_threads((Number::type)2.5) reduction(+ : count)
  count += 1000;
  check("aliases", count, 2433);

  count = 0;
#pragma omp parallel num_threads(sizeof(Box<3>::bytes)) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(sizeof(Bytes<4>)) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(sizeof(Box<6>) + 1) reduction(+ : count)
  count += 100;
#pragma omp parallel num_threads((Holder<int>::type)3.5) reduction(+ : count)
  count += 1000;
  check("types", count, 3243);

  count = 0;
#pragma omp parallel num_threads(number<3>) reduction(+ : count)
  count += 1;
#pragma omp parallel num_threads(same<int>(n)) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(plus<2>(n)) reduction(+ : count)
  count += 100;
#pragma omp parallel num_threads(size<Box<3>::bytes>()) reduction(+ : count)
  count += 1000;
  check("names with arguments", count, 3423);

  count = 0;
#pragma omp parallel num_threads(n + Box<1>::threads) if (Box<3>::is_big)      \
    firstprivate(n) reduction(+ : count)
  count += n;
#pragma omp parallel num_threads(3) if (Box<2>::is_big) reduction(+ : count)
  count += 10;
#pragma omp parallel num_threads(                                              \
        Box<7>::threads > n ? 2 : 1) if (n == 2 && Box<8>::is_big)             \
    reduction(+ : count)
  count += 100;
  int owners[4] = {};
#pragma omp parallel for num_threads(2) schedule(static, Box<2>::threads)
  for (int i = 0; i < 4; ++i)
    owners[i] = i / 2 + 1;
  for (int owner : owners)
    count += owner * 1000;
  check("clauses", count, 6216);

  count = 0;
#pragma omp parallel num_threads(2) firstprivate(n) reduction(+ : count)
  {
#pragma omp parallel num_threads(Box<3>::threads) if (Box<4>::sum(n) > 5)      \
    reduction(+ : count)
    count += same<short>(1);
#pragma omp parallel num_threads(Three::threads) if (same<long>(n) > 2)        \
    reduction(+ : count)
    count += 10 * plus<2>(-1);
  }
  check("nested", count, 26);

  check("class template", Box<2>().run(), 423);
  check("function template", runTemplate<char, 2>(1), 442432);
  std::printf("%s\n", failures == 0 ? "ok" : "wrong");
  return failures;
}
