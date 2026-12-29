// Names in an inlined function mean the same as before, whatever they mean at
// the place of the call
#include <stdio.h>

static int failures = 0;

static void check(int number, int value, int expected) {
  if (value != expected) {
    printf("%d: %d instead of %d\n", number, value, expected);
    ++failures;
  }
}

// The functions with static variables aren't inlined.
int size = 7;
int later(int value) {
  static int calls = 0;
  return value + 0 * ++calls;
}
struct Item {
  char data[77];
};
Item make(int) { return Item(); }
enum class Mode { on = 30, off };
template <class T> struct Holder {
  T values[9];
};
enum Color { red, green = 5 };
typedef int Number;

namespace outer {
namespace inner {
int size = 20;
int later(int value) {
  static int calls = 0;
  return value * 20 + 0 * ++calls;
}
struct Item {
  int value;
  Item(int initial) : value(initial) {}
  int get() const {
    static int calls = 0;
    return value + 0 * ++calls;
  }
};
int operator+(const Item &left, const Item &right) {
  static int calls = 0;
  return left.value * 10 + right.value + 0 * ++calls;
}
Item make(int value) {
  static int calls = 0;
  return Item(value + 0 * ++calls);
}
enum class Mode { on = 3, off };
template <class T> struct Holder {
  T value;
  typedef T type;
};
typedef Holder<int> Integers;

static int values(int value) { return later(value) + size; }
static int types(int value) {
  Item item = make(value);
  const Item &reference = item;
  Integers integers = {value};
  Holder<Item> holder = {make(2)};
  Integers::type number = 4;
  Mode mode = Mode::on;
  Item *pointer = new Item(5);
  int result = (item + reference) + integers.value + holder.value.get() +
               number + (int)mode + pointer->value +
               (mode == Mode::on ? 1 : 2) + static_cast<int>(Mode::off);
  delete pointer;
  for (Item step(1); step.value < 3; ++step.value)
    result += step.get();
  try {
    if (value > 100)
      throw Item(1);
  } catch (const Item &item) {
    result = item.value;
  }
  auto add = [&](Item item) { return item.get() + result; };
  return add(Item(2)) + Item(3).get();
}
} // namespace inner
using inner::types;
using inner::values;
} // namespace outer

struct Base {
  int value;
  typedef int Number;
  enum { limit = 9 };
  static int add(int number) {
    static int calls = 0;
    return number + 1 + 0 * ++calls;
  }
  virtual int kind() const {
    static int calls = 0;
    return 1 + 0 * ++calls;
  }
  virtual ~Base() {}
};
struct Derived : Base {
  int value;
  Derived(int initial) : value(initial) { Base::value = initial * 2; }
  int kind() const {
    static int calls = 0;
    return 2 + 0 * ++calls;
  }
  int members(int number) const {
    Number last = limit;
    return add(number) + Base::value * 100 + value + last +
           Base::kind() * 1000 + kind() * 10000;
  }
  static int statics(int number) {
    Number copy = number;
    return add(copy) + limit;
  }
};

static int globals(int value) {
  Item item;
  Number number = green;
  return later(value) + size + number + (int)sizeof(item);
}

int main() {
  int a = outer::values(3);
  check(1, a, 80);
  a = outer::types(3);
  check(2, a, 63);
  {
    using namespace outer;
    a = types(4);
    check(3, a, 75);
  }
  Derived derived(3);
  a = derived.members(1);
  check(4, a, 21614);
  a = Derived::statics(5);
  check(5, a, 15);
  {
    int size = a, green = a + 1;
    struct Item {
      int data;
    } item = {a};
    typedef char Number;
    Number letter = 1;
    a = globals(3);
    check(6, a, 92);
    check(7, size + green + item.data + letter, 47);
  }
  return failures;
}
