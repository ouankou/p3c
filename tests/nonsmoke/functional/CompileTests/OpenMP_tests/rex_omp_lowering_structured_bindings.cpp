/* Structured bindings in regions */
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

struct point {
  int x, y;
};

struct entry {
  const std::string name;
  std::vector<int> values;
  point &place;
};

static void objects() {
  point first = {3, 4};
  const point second = {5, 6};
  int sum = 0;
#pragma omp parallel num_threads(1)
  {
    auto [a, b] = first;
    auto &[x, y] = first;
    const auto &[c, d] = second;
    a += 10;
    x++;
    sum += a * b + x * y + c - d;
  }
  std::printf("%d %d\n", sum, first.x);
  entry record = {"name", {1, 2, 3}, first};
#pragma omp parallel num_threads(1)
  {
    auto &[name, values, place] = record;
    values.push_back(name.size());
    place.y = 9;
  }
#pragma omp parallel num_threads(1)
  if (auto [name, values, place] = record; name == "name")
    sum = values[3] + place.y;
  std::printf("%d %zu\n", sum, record.values.size());
}

// The names stand for elements, or for the results of `get`.
static void arrays_and_tuples() {
  int numbers[3] = {3, 4, 5};
  std::string words[2] = {"ab", "c"};
  std::tuple<int, double> pair(3, 0.5);
  double sum = 0;
#pragma omp parallel num_threads(1)
  {
    auto [a, b, c] = numbers;
    auto &[d, e, f] = numbers;
    d = 10;
    auto [left, right] = words;
    left += right;
    auto &[number, half] = pair;
    number++;
    sum = a + b + c + e + f + left.size() + number + half;
  }
  std::printf("%g %d %s %d\n", sum, numbers[0], words[0].c_str(),
              std::get<0>(pair));
}

static void constructs(const std::map<std::string, int> &counts) {
  std::vector<point> points = {{1, 2}, {3, 4}, {5, 6}, {7, 8}};
  int sum = 0, all = 0;
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < 4; i++) {
    for (const auto &[key, count] : counts)
      sum += key.size() * count;
    auto [x, y] = points[i];
    sum += x * y;
  }
#pragma omp parallel num_threads(2)
  {
#pragma omp single
    {
      auto [x, y] = points[1];
#pragma omp atomic
      all += x - y;
    }
#pragma omp critical
    for (auto [x, y] : points)
      all += x + y;
  }
#pragma omp parallel
#pragma omp single
#pragma omp task firstprivate(points) shared(all)
  {
    auto &[x, y] = points[2];
    x = 100;
#pragma omp atomic
    all += x + y;
  }
  std::printf("%d %d %d\n", sum, all, points[2].x);
}

template <typename Pair, typename Value, int Size>
static Value instances(const Pair &pair, const Value (&values)[Size]) {
  Value sum = Value();
#pragma omp parallel num_threads(1)
  {
    auto [left, right] = pair;
    const auto &[first, second, third] = values;
    left += right;
    sum = left + first + second * third;
  }
  auto difference = [&](point where) {
    int result = 0;
#pragma omp parallel num_threads(1)
    {
      auto [x, y] = where;
      result = x - y;
    }
    return result;
  };
  return sum + difference(point{9, 2});
}

int main() {
  objects();
  arrays_and_tuples();
  constructs({{"a", 1}, {"bc", 2}});
  const int numbers[3] = {1, 2, 3};
  const double parts[3] = {0.5, 0.25, 2};
  std::printf("%d %g\n", instances(point{3, 4}, numbers),
              instances(std::pair<double, int>(1.5, 2), parts));
  return 0;
}
