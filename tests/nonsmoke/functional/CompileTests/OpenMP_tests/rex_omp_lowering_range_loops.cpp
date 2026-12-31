/* Range-based loops of directives */
#include <array>
#include <cstdio>
#include <deque>
#include <string>
#include <vector>

namespace shelf {
struct item {
  int weight, count;
};
// Only functions of this namespace give the iterators.
struct box {
  item items[4];
};
inline const item *begin(const box &values) { return values.items; }
inline const item *end(const box &values) { return values.items + 4; }

// One member alone doesn't count.
struct tail {
  int values[3];
  const int *begin() const { return values + 1; }
};
inline const int *begin(const tail &range) { return range.values; }
inline const int *end(const tail &range) { return range.values + 3; }
struct head {
  int values[3];
  const int *end() const { return values + 2; }
};
inline const int *begin(const head &range) { return range.values; }
inline const int *end(const head &range) { return range.values + 3; }
} // namespace shelf

static int made = 0;
static std::vector<int> make(int size) {
  std::vector<int> result;
  for (int i = 0; i < size; i++)
    result.push_back(i * i);
#pragma omp atomic
  made++;
  return result;
}

// A temporary range ends with its loop.
static int alive = 0;
struct lease {
  int values[4];
  lease() : values{1, 2, 3, 4} {
#pragma omp atomic
    ++alive;
  }
  lease(const lease &) = delete;
  ~lease() {
#pragma omp atomic
    --alive;
  }
  const int *begin() const { return values; }
  const int *end() const { return values + 4; }
};
static int leases(int kind) {
  int sum = 0;
  switch (kind) {
  case 0:
#pragma omp parallel for reduction(+ : sum)
    for (int value : lease())
      sum += value;
    sum = 10 * sum + alive;
    break;
  case 1:
    sum = -1;
    break;
  default:
#pragma omp parallel for reduction(+ : sum)
    for (int value : lease())
      sum += value;
  }
  return 10 * sum + alive;
}

static int containers(std::vector<int> &values, const shelf::box &things) {
  int sum = 0;
  int table[5] = {1, 2, 3, 4, 5};
#pragma omp parallel for
  for (int &value : values)
    value += 2;
#pragma omp parallel for reduction(+ : sum) schedule(dynamic, 3)
  for (int value : values)
    sum += value;
#pragma omp parallel for reduction(+ : sum)
  for (const auto &row : table) {
    if (row == 3)
      continue;
    sum += 1000 * row;
  }
#pragma omp parallel for reduction(+ : sum)
  for (const auto &thing : things)
    sum += 100000 * thing.weight * thing.count;
#pragma omp parallel for reduction(+ : sum) schedule(static, 1)
  for (auto [weight, count] : things)
    sum += weight - count;
  // The range is evaluated once and lives as long as the loop.
#pragma omp parallel reduction(+ : sum) num_threads(3)
#pragma omp for
  for (int value : make(12))
    sum += value;
#pragma omp parallel for reduction(+ : sum)
  for (auto value : {3, 5, 7})
    sum += value;
  return sum;
}

static long constructs(std::vector<long> &values) {
  std::array<int, 3> factors = {1, 10, 100};
  long sum = 0;
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (long value : values)
    for (int factor : factors)
      sum += value * factor;
#pragma omp parallel for collapse(3) reduction(+ : sum)
  for (int factor : factors)
    for (int i = 0; i < 2; i++)
      for (const long &value : values) {
        sum += value + factor * i;
      }
  long digits[10] = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
#pragma omp simd reduction(+ : sum)
  for (long digit : digits)
    sum += digit;
#pragma omp parallel
#pragma omp single
#pragma omp taskloop grainsize(2)
  for (long &value : values)
    value *= 2;
#pragma omp parallel for reduction(+ : sum)
#pragma omp tile sizes(2)
  for (long value : values)
    sum += value;
#pragma omp parallel for reduction(+ : sum)
#pragma omp unroll partial(3)
  for (long value : values)
    sum += value;
#pragma omp teams num_teams(2) reduction(+ : sum)
#pragma omp distribute
  for (long value : values)
    sum += value;
  return sum;
}

template <typename Range> static double total(Range &values) {
  double sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (const auto &value : values)
    sum += value;
#pragma omp parallel for
  for (auto &value : values)
    value = value + 1;
  for (auto value : values)
    sum += value;
  return sum;
}

template <typename Range> static int plain(const Range &values) {
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (int value : values)
    sum += value;
  return sum;
}

static int parts(const shelf::tail &tail, const shelf::head &head) {
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (int value : tail)
    sum += value;
#pragma omp parallel for reduction(+ : sum)
  for (int value : head)
    sum += 10 * value;
  return sum;
}

template <typename T, int N> static T pairs(const T (&values)[N]) {
  T sum = T();
  std::vector<T> more(values, values + N);
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (T left : values)
    for (const T &right : more)
      sum += left * right;
  return sum;
}

// The object owns the range.
struct store {
  std::deque<std::string> names;
  template <typename Suffix> void append(Suffix suffix) {
#pragma omp parallel for
    for (auto &name : names)
      name += suffix;
  }
  int length() const {
    int sum = 0;
#pragma omp parallel for reduction(+ : sum)
    for (const std::string &name : names)
      sum += name.size();
    return sum;
  }
};

int main() {
  std::vector<int> values;
  for (int i = 0; i < 20; i++)
    values.push_back(i);
  shelf::box things = {{{1, 2}, {3, 4}, {5, 6}, {7, 8}}};
  std::printf("%d\n", containers(values, things));
  std::printf("%d %d %d\n", leases(0), leases(1), leases(2));
  std::vector<long> numbers = {4, 8, 15, 16, 23};
  std::printf("%ld\n", constructs(numbers));
  double array[3] = {0.5, 1.5, 2.5};
  std::printf("%g %g %g\n", total(array), total(values), total(numbers));
  const int small[3] = {1, 2, 3};
  std::printf("%d %g\n", pairs(small), pairs({0.5, 0.25}));
  shelf::tail tail = {{1, 2, 3}};
  shelf::head head = {{4, 5, 6}};
  std::printf("%d %d %d\n", plain(tail), plain(head), parts(tail, head));
  store names = {{"a", "bc", "", "def"}};
  names.append("xy");
  names.append('z');
  std::printf("%d %s %d\n", names.length(), names.names[3].c_str(), made);
  return 0;
}
