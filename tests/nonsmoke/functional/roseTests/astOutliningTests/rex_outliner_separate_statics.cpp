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

namespace space {
static int number = 4;
static int get() {
  static int calls = 10;
  return calls++ + number;
}
} // namespace space

class item {
  static int count;
  int value;

public:
  item(int v) : value(v) { ++count; }
  int get();
  friend int peek(item &);
  static int created() { return count; }
};
int item::count = 0;
int item::get() { return value * 2; }
int peek(item &i) { return i.value; }

int main() {
  int result = 0;
  const int *first = table;
  function same = twice;
  item one(4);
  numbered();
#pragma rose_outline
  {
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
  }
  CHECK(result == 9 + 6 + 4 + 2);
  CHECK(next() == 3 && counter == 107);
  CHECK(space::get() == 22 && space::number == 11);
  CHECK(text == "ahidden" && list.size() == 6 && list[5] == 1);
  CHECK(kind == large && item::created() == 2 && numbered() == 3);
  return errors;
}
