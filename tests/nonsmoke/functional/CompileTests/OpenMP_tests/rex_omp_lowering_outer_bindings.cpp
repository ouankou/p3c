/* Regions that use the names of structured bindings around them. Clang doesn't
   accept this program, so it checks its results itself. */
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

struct point {
  int x, y;
};

static int errors = 0;

static void check(bool condition, int line) {
  if (!condition) {
    std::printf("line %d\n", line);
    errors++;
  }
}

static void shared_names() {
  point object = {3, 4};
  auto &[x, y] = object;
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
#pragma omp atomic
    x += 2;
    sum += y;
  }
  check(object.x == 7 && sum == 8, __LINE__);

  std::tuple<int, std::string> pair(3, "ab");
  int numbers[2] = {7, 8};
  auto &[number, text] = pair;
  auto &[first, second] = numbers;
#pragma omp parallel num_threads(1)
  {
    number += 2;
    text += "c";
    second = number + first;
  }
  check(std::get<0>(pair) == 5 && std::get<1>(pair) == "abc", __LINE__);
  check(numbers[1] == 12, __LINE__);
}

static void clauses() {
  auto [x, y] = point{3, 4};
  int sum = 0;
#pragma omp parallel num_threads(2) firstprivate(x) reduction(+ : sum)
  {
    x += 2;
    sum += x + y;
  }
  check(x == 3 && sum == 18, __LINE__);
#pragma omp parallel num_threads(3) reduction(+ : x)
  x += y;
  check(x == 15, __LINE__);
#pragma omp parallel for lastprivate(y)
  for (int i = 0; i < 20; i++)
    y = i;
  check(y == 19, __LINE__);
}

static void constructs() {
  std::vector<point> points = {{1, 2}, {3, 4}};
  int sum = 0;
  for (const auto &[x, y] : points) {
#pragma omp parallel for reduction(+ : sum)
    for (int i = 0; i < y; i++)
      sum += x;
  }
  check(sum == 14, __LINE__);
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    auto [x, y] = points[1];
#pragma omp task shared(sum)
    sum = x * y;
#pragma omp taskwait
    x = 0;
  }
  check(sum == 12, __LINE__);
#pragma omp parallel num_threads(2)
  {
    auto [x, y] = points[0];
#pragma omp for reduction(+ : sum)
    for (int i = 0; i < 10; i++)
      sum += x + y;
  }
  check(sum == 42, __LINE__);
}

int main() {
  shared_names();
  clauses();
  constructs();
  return errors;
}
