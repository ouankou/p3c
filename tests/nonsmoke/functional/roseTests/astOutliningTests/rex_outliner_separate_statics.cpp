// The outlined function gets a file of its own, but uses what belongs to this
// file only: static variables and functions, and an unnamed enumeration. Both
// files have to use the same objects.
#include <string>
#include <vector>

static int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1

static int counter = 0;
static int next(int step = 1) {
  static int calls = 0;
  counter += step;
  return ++calls;
}
static int twice(int x) { return 2 * x; }
static int twice(double x) { return (int)(3 * x); }
static const std::string suffix = "hidden";
static std::string text = "a";
static constexpr int table[] = {1, 2, 3};
typedef int (*function)(int);
static function chosen = twice;
static std::vector<int> list;
static void fill(int n);
static void fill(int n) {
  for (int i = 0; i < n; ++i)
    list.push_back(i);
}
enum { small, large } kind = small;
inline int numbered() {
  static int number = 0;
  return ++number;
}
// Only their definitions tell what these functions return.
auto deduced() {
  static int number = 0;
  return ++number;
}
decltype(auto) last() {
  static int number = 5;
  return (number);
}
auto counting() {
  return [] {
    static int number = 0;
    return ++number;
  };
}
static auto own() {
  static int number = 0;
  return ++number;
}
static auto trailing() -> int {
  static int number = 0;
  return ++number;
}
// Without static, it has one object for each thread, too.
static int in_thread() {
  thread_local int number = 0;
  return ++number;
}
template <typename T> static auto of_type() {
  thread_local T number = 0;
  return number += 2;
}
// Nothing uses the constant, but its initializer runs.
static int starts = 0;
static int start() {
  static const int number = ++starts;
  return 0;
}

namespace space {
static int number = 4;
static int get() {
  static int calls = 10;
  return calls++ + number;
}
} // namespace space

namespace {
class hidden {
  struct state {
    int n;
    state() : n(4) {}
  };
  static state last;
  static int first, second;

protected:
  static int next(int n) {
    static int sum = 5;
    return sum += n;
  }

public:
  static int run() { return next(first) + ++second + ++last.n; }
};
int hidden::first = 1, hidden::second = 2;
hidden::state hidden::last;
} // namespace

class item {
  static int count;
  int value;

public:
  item(int v) : value(v) { ++count; }
  int get();
  friend int peek(item &);
  static int created() { return count; }
  auto total(int by);
};
auto item::total(int by) {
  static int sum = 0;
  return sum += by;
}
int item::count = 0;
int item::get() { return value * 2; }
int peek(item &i) { return i.value; }

int main() {
  int result = 0;
  const int *first = table;
  function same = twice;
  item one(4);
  numbered();
  deduced();
  counting()();
  one.total(3);
  own();
  trailing();
  in_thread();
  of_type<int>();
  start();
#pragma rose_outline
  {
    CHECK(start() == 0 && starts == 1);
    CHECK(next() == 1);
    CHECK(next(5) == 2);
    result += twice(3) + twice(1.0);
    counter += 100;
    space::number += 7;
    CHECK(space::get() == 21);
    text += suffix;
    fill(4);
    fill(2);
    kind = large;
    item two(3);
    result += two.get() + peek(one) + item::created();
    CHECK(first == table && chosen == same && same == (function)twice);
    CHECK(numbered() == 2);
    CHECK(hidden::run() == 6 + 3 + 5);
    CHECK(deduced() == 2 && counting()() == 2 && one.total(4) == 7);
    CHECK(own() == 2 && trailing() == 2);
    CHECK(in_thread() == 2 && of_type<int>() == 4);
    last() += 2;
  }
  CHECK(result == 9 + 6 + 4 + 2);
  CHECK(next() == 3 && counter == 107);
  CHECK(space::get() == 22 && space::number == 11);
  CHECK(text == "ahidden" && list.size() == 6 && list[5] == 1);
  CHECK(kind == large && item::created() == 2 && numbered() == 3);
  CHECK(hidden::run() == 7 + 4 + 6);
  CHECK(deduced() == 3 && counting()() == 3 && one.total(1) == 8);
  CHECK(own() == 3 && trailing() == 3);
  CHECK(in_thread() == 3 && of_type<int>() == 6);
  CHECK(last() == 7);
  return errors;
}
