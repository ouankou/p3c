#include <cstdio>
#include <vector>

// The clauses of directives without a statement have any expression.

namespace app {
enum class level { one = 1, two };
template <typename T> constexpr int bytes() { return sizeof(T); }
int count(int value) { return value; }
int count(double value) { return static_cast<int>(value) + 100; }
} // namespace app
template <typename T, int N> struct table {
  T values[N];
  int updates = 0;
  bool wanted(int limit) const { return updates > limit; }
  T work(T start) {
    T sum = start;
#pragma omp target enter data map(to : values) if (this -> wanted(N * 100))
#pragma omp parallel num_threads(2) reduction(+ : sum)
    {
#pragma omp for
      for (int i = 0; i < N; ++i) {
        sum += values[i];
#pragma omp cancel for if (wanted(app::bytes<T>()))
      }
    }
#pragma omp target exit data map(from : values) if (wanted(sizeof(T) * N))
    return sum;
  }
};
int main() {
  table<int, 4> a{{1, 2, 3, 4}};
  table<double, 3> b{{.5, 1.5, 2}};
  std::vector<int> list(3);
  std::printf("%d %g\n", a.work(1), b.work(2));
  auto change = [&](int by) {
#pragma omp target update to(a) if (list.size() > static_cast<unsigned>(by))
    a.updates += by;
#pragma omp target update from(a) if (app::count(1.5) < 100)                   \
    device(app::count('a') - 97)
    return a.updates;
  };
  std::printf("%d %d\n", change(3), change(4));
  if (int next = change(0)) {
#pragma omp target update to(a) if (next < static_cast<int>(app::level::two))
  }
  return 0;
}
