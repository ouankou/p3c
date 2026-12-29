// The file for the device gets a copy of the program with all the classes,
// functions and instances of the standard library that it uses.
#include <cstdio>
#include <functional>
#include <tuple>
#include <vector>

static int sum(const std::vector<int> &values) {
  int result = 0;
  for (int value : values)
    result += value;
  return result;
}

int main() {
  std::vector<int> values = {4, 3, 2, 1};
  std::function<int(int)> twice = [](int value) { return 2 * value; };
  std::tuple<int, double> pair(7, 8.0);
  int result = 0;
#pragma omp target map(tofrom : result)
#pragma omp teams distribute parallel for reduction(+ : result)
  for (int i = 0; i < 10; ++i)
    result += i;
  std::printf("%d %d %d %d\n", result, sum(values), twice(9),
              std::get<0>(pair) + int(std::get<1>(pair)));
  return 0;
}
