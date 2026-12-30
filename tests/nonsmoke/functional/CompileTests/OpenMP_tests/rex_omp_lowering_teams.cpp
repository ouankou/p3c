#include <cstdio>
#include <omp.h>

// Teams in templates and lambdas
template <class T, int Teams> struct table {
  T values[50];
  T scale;

  T fill(T first) {
    T sum = 0;
#pragma omp teams distribute parallel for num_teams(Teams) firstprivate(first) \
    reduction(+ : sum)
    for (int i = 0; i < 50; i++) {
      values[i] = first + scale * i;
      sum += values[i];
    }
    return sum;
  }

  T largest() const {
    T result = values[0];
#pragma omp teams loop reduction(max : result)
    for (int i = 1; i < 50; ++i)
      if (values[i] > result)
        result = values[i];
    return result;
  }
};

struct counter {
  int count;
  explicit counter(int start) : count(start) {}
  counter(const counter &other) : count(other.count + 1) {}
};

template <class T> int count(T *numbers, int n) {
  int result = 0;
#pragma omp teams num_teams(3) reduction(+ : result)
  {
    int own = 0;
#pragma omp distribute
    for (int i = 0; i < n; ++i)
      own += numbers[i] > 3;
    result += own;
  }
  return result;
}

int main() {
  table<double, 2> numbers;
  numbers.scale = 0.5;
  std::printf("%.1f %.1f\n", numbers.fill(1), numbers.largest());
  table<int, 3> integers;
  integers.scale = -2;
  std::printf("%d %d\n", integers.fill(7), integers.largest());
  std::printf("%d\n", count(numbers.values, 50));

  counter start(5);
  int total = 0;
  bool same = true;
  auto run = [&](int teams) {
#pragma omp teams num_teams(teams) firstprivate(start) reduction(+ : total)    \
    reduction(&& : same)
    {
      total += start.count > 5;
#pragma omp parallel num_threads(2) reduction(&& : same)
      same = same && omp_get_num_teams() <= 3 &&
             omp_get_team_num() < omp_get_num_teams();
    }
  };
  run(3);
  std::printf("%d %d %d\n", total, same, start.count);
  int last = 0;
#pragma omp teams distribute lastprivate(last) dist_schedule(static, 3)
  for (long i = 90; i > 0; i -= 3)
    last = static_cast<int>(i);
  std::printf("%d\n", last);

  // Each team has a copy, and each of its threads has a copy of that one.
  int copied = 0;
#pragma omp teams distribute parallel for num_teams(2) firstprivate(start)     \
    reduction(max : copied)
  for (int i = 0; i < 20; i++)
    if (start.count > copied)
      copied = start.count;
  // The threads of a loop construct share the copy of their team.
  int shared = 0;
#pragma omp teams loop num_teams(2) firstprivate(start) reduction(max : shared)
  for (int i = 0; i < 20; i++)
    if (start.count > shared)
      shared = start.count;
  std::printf("%d %d\n", copied, shared);
  return 0;
}
