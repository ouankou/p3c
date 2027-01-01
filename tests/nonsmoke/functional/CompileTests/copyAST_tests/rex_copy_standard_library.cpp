// Copies the classes, functions and instances of the standard library that
// programs use most.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <variant>
#include <vector>

int main() {
  std::vector<int> values = {4, 3, 2, 1};
  std::vector<int> copy(values.size());
  std::copy(values.begin(), values.end(), copy.begin());
  std::sort(copy.begin(), copy.end(), std::greater<int>());
  std::set<int> sorted(copy.begin(), copy.end());
  std::map<std::string, int> count;
  count["first"] = 5;
  count["second"] += 6;
  std::unordered_map<int, std::string> names = {{1, "one"}, {2, "two"}};
  std::function<int(int)> twice = [](int value) { return 2 * value; };
  std::tuple<int, double> pair(7, 8.0);
  auto text = std::make_unique<std::string>("text");
  auto shared = std::make_shared<std::vector<int>>(values);
  std::optional<int> maybe =
      sorted.count(3) ? std::optional<int>(3) : std::nullopt;
  std::variant<int, std::string> either = names.at(2);
  auto greater = [](int left, int right) { return left > right; };
  std::set<int, decltype(greater)> reversed(greater);
  reversed.insert(copy.begin(), copy.end());
  std::priority_queue<int, std::vector<int>, decltype(greater)> queue(greater);
  queue.push(5);
  auto add = std::bind([](int left, int right) { return left + right; }, 1,
                       std::placeholders::_1);
  std::ostringstream stream;
  stream << std::accumulate(values.begin(), values.end(), 0) << ' '
         << count["first"] + count["second"] << ' ' << twice(9) << ' '
         << std::get<0>(pair) + std::get<1>(pair) << ' ' << *text << ' '
         << shared->size() << ' ' << maybe.value_or(0) << ' '
         << std::get<std::string>(either) << ' ' << *reversed.begin() << ' '
         << queue.top() << ' ' << add(6);
  std::cout << stream.str() << std::endl;
  return 0;
}
