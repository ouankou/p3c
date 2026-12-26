// Directives written with _Pragma in classes and templates. A lost directive
// changes the number of threads that count.
#include <cstdio>

#define TEXT(X) #X
#define PRAGMA(X) _Pragma(TEXT(X))
#define TEAM _Pragma("omp parallel num_threads(3)")
#define COUNT(V) _Pragma("omp atomic") V++
#define TEAM_COUNT(V) TEAM COUNT(V)
#define SUM(V, LIST, N)                                                        \
  PRAGMA(omp parallel for reduction(+ : V))                                    \
  for (int k = 0; k < N; k++) V += LIST[k]

namespace counters {
_Pragma("omp declare target") int twice(int value);
_Pragma("omp end declare target")
int twice(int value) { return 2 * value; }

struct Counter {
  int count = 0;
  void run() {
    TEAM_COUNT(count);
    _Pragma("omp parallel num_threads(2)") {
      _Pragma("omp critical") count += 10;
    }
  }
};
} // namespace counters

int total(const int *values, int n) {
  int sum = 0;
  SUM(sum, values, n);
  _Pragma("omp parallel for reduction(+ : sum)")
  for (int i = 0; i < n; i++)
    sum += values[i];
  return sum;
}

template <class T> void add(T &sum, T value) {
  _Pragma("omp critical") sum += value;
  _Pragma("omp barrier")
  COUNT(sum);
}

int main() {
  counters::Counter counter;
  counter.run();
  std::printf("%d\n", counter.count);

  const int values[] = {1, 2, 3, 4};
  std::printf("%d %d\n", total(values, 4), counters::twice(4));

  int count = 0;
  if (count == 0)
    TEAM_COUNT(count);
  else
    TEAM count = 0;
  TEAM { TEAM_COUNT(count); }
  std::printf("%d\n", count > 3);
  count = 0;
  TEAM add(count, 5);
  std::printf("%d\n", count);
  return 0;
}
