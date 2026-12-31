// Clauses call functions that share their names with others.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <omp.h>
#include <string>
#include <vector>

static int count(int n) { return n; }
static int count(double) { return 1; }
static int count(const std::vector<int> &values) {
  return static_cast<int>(values.size());
}

namespace library {
struct Team {
  int size;
  // Only a call with a team finds these.
  friend int threads(const Team &team) { return team.size; }
  friend int threads(const Team &team, int more) { return team.size + more; }
};
int limit(const Team &team) { return team.size - 1; }
} // namespace library
int limit(int n) { return n + 1; }

struct Work {
  std::vector<int> sizes;

  int size(int index) { return sizes[index]; }
  int size() const { return static_cast<int>(sizes.size()); }

  int run() {
    int sum = 0;
#pragma omp parallel num_threads(size(1)) reduction(+ : sum)
    sum += size();
#pragma omp parallel for num_threads(this->size()) reduction(+ : sum)          \
    schedule(static, size(0))
    for (int i = 0; i < 100; ++i)
      sum += i;
    return sum;
  }
};

// The members of a class template are no function templates.
template <class Number> struct Crew {
  Number sizes[2];

  int size(int index) { return static_cast<int>(sizes[index]); }
  int size() const { return 2; }
  static int limit(int n) { return n - 1; }
  static int limit(double) { return 1; }

  int run(int n) {
    int sum = 0;
#pragma omp parallel num_threads(size(1)) if (limit(n) > 1) reduction(+ : sum)
    sum += size();
    return sum;
  }
};

template <class Number> struct Position {
  Number *place;
};
template <class Left, class Right>
bool operator==(const Position<Left> &left, const Position<Right> &right) {
  return left.place == right.place;
}

template <class Number> int doubled(Number number) {
  int result = 0;
#pragma omp parallel num_threads(count(3)) reduction(+ : result)
  result += static_cast<int>(number + number);
  return result;
}

static int threadsOf(int n) { return n * omp_get_num_threads(); }

int main() {
  int results[16] = {};
  const std::vector<int> values(3, 5);
  const library::Team team{3};
  Work work{{2, 4, 6}};
  std::map<std::string, int> sizes{{"small", 2}, {"large", 4}};
  const std::string name = "large";
  int n = 2;
  const Position<int> first{&n};
  const Position<const int> second{&n};

#pragma omp parallel num_threads(count(n))
#pragma omp single
  results[0] = threadsOf(1);
#pragma omp parallel num_threads(count(2.5))
#pragma omp single
  results[1] = threadsOf(1);
#pragma omp parallel num_threads(count(values))
#pragma omp single
  results[2] = threadsOf(1);
#pragma omp parallel num_threads(threads(team))
#pragma omp single
  results[3] = threadsOf(1);
#pragma omp parallel num_threads(threads(team, n))
#pragma omp single
  results[4] = threadsOf(1);
#pragma omp parallel num_threads(limit(team)) if (limit(n) > 2)
#pragma omp single
  results[5] = threadsOf(1);
#pragma omp parallel num_threads(sizes.at(name)) if (values.at(1) == 5)
#pragma omp single
  results[6] = threadsOf(1);
#pragma omp parallel num_threads(4) if (name.find("small") == 0)
#pragma omp single
  results[7] = threadsOf(1);
#pragma omp parallel num_threads(values.front()) if (sizes.count(name) == 1)
#pragma omp single
  results[8] = threadsOf(1);
#pragma omp parallel num_threads(work.size(n)) if (values.begin() !=           \
                                                       values.end())
#pragma omp single
  results[9] = threadsOf(1);
  results[10] = work.run();
  results[11] = doubled(2.5);

  // A using-declaration of the header has these names.
#pragma omp parallel num_threads(std::abs(-3))
#pragma omp single
  results[12] = threadsOf(1);
#pragma omp parallel num_threads(4) if (std::strlen("ab") == 2)
#pragma omp single
  results[13] = threadsOf(1);
  results[14] = Crew<long>{{2, 3}}.run(3);
  // A template compares positions of different types.
#pragma omp parallel num_threads(4) if (first == second)
#pragma omp single
  results[15] = threadsOf(1);

  for (int result : results)
    std::printf("%d ", result);
  std::printf("\n");
}
