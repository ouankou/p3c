// A program with classes and functions of the C++ standard library must work
// after a round trip through AST JSON.
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <tuple>
#include <vector>

int main() {
  std::map<char, std::vector<int>> lists;
  lists['e'] = {2, 4};
  lists['o'] = {1, 3};
  std::set<int> numbers;
  for (const auto &[name, list] : lists)
    numbers.insert(list.begin(), list.end());
  int digits = 0;
  for (int number : numbers)
    digits = digits * 10 + number;
  if (digits != 1234)
    return 1;

  std::function<int(int)> twice = [](int x) { return 2 * x; };
  auto pair = std::make_tuple(twice(3), std::make_unique<int>(4));
  return std::get<0>(pair) + *std::get<1>(pair) == 10 ? 0 : 2;
}
