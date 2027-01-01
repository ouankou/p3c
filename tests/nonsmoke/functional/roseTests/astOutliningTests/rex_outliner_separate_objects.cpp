// The outlined function gets a file of its own. Other files can't name the
// objects of unnamed namespaces, and each file has its own objects of a header.
// The program still has one of each, and creates them once.
#include "rex_outliner_separate_objects.h"

#include <algorithm>
#include <string>
#include <vector>

static int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1

int created = 0;
struct registrar {
  int number;
  registrar() : number(++created) {}
  ~registrar() { --created; }
};
static int next() { return ++created; }

// Nothing in the outlined function uses these.
static registrar unused;
static registrar first_of_two, second_of_two;
static const int computed = next();
namespace space {
static registrar inner;
namespace {
registrar hidden;
int from_hidden = hidden.number;
int *to_hidden = &hidden.number;
int unused_function() { return hidden.number + from_hidden + *to_hidden; }
} // namespace
} // namespace space

namespace {
int counter = 1;
#define COUNT counter
const int fixed = 5;
const std::string name = "hidden";
std::vector<int> values = {3, 4};
int table[3] = {1, 2, 3};
int &same = counter;
enum class mode { off, on } current = mode::off;

struct state {
  static int count;
  static registrar member;
  int value = ++counter;
  int add(int n) { return value += n + ++count; }
};
int state::count = 0;
registrar state::member;
state object;

int step() {
  static int steps = 0;
  return ++steps;
}
int plain(int n) { return n + ++counter; }
struct item {
  int value;
  static bool less(const item &a, const item &b) { return a.value < b.value; }
};
std::vector<item> items = {{3}, {1}, {2}};

template <typename T> struct holder {
  T value = T(++counter);
  virtual T get() { return value + T(++counter); }
  virtual ~holder() { --counter; }
};

template <typename T> T increase(T n) {
  counter += 1;
  return n + counter;
}
} // namespace

namespace space {
namespace {
int counter = 10;
}
int read() { return counter; }
} // namespace space

int with_default(int n = ++counter) { return n; }

struct entry {
  const char *text;
  int *place;
  int (*function)(int);
  const int *constant;
};
static const entry entries[] = {{"one", &counter, plain, &fixed},
                                {"two", &calls, record, &limit}};

int main() {
  const int *known = &fixed;
  const std::string *text = &name;
  int (*function)(int) = plain;
  const entry *all = entries;
  const int count = created;
  CHECK(count == 7);
#pragma rose_outline
  {
    CHECK(created == count);
    CHECK(++counter == 3 && ++COUNT == 4);
    same += 1;
    CHECK(++space::counter == 11);
    CHECK(known == &fixed && text == &name && name.size() == 6);
    CHECK(function == plain && plain(1) == 7);
    CHECK(increase(1) == 8 && increase(0.5) == 8.5);
    CHECK(step() == 1);
    values.push_back(5);
    table[1] = 7;
    CHECK(sizeof(table) / sizeof(table[0]) == 3);
    current = mode::on;
    CHECK(object.add(1) == 4 && state::member.number == count);
    state local;
    CHECK(local.value == 9 && local.add(1) == 12);
    CHECK(with_default() == 10);
    CHECK(all == entries && ++*entries[0].place == 11);
    CHECK(entries[0].constant == &fixed && entries[1].constant == &limit);
    CHECK(entries[0].function(0) == 12 && entries[1].function(4) == 4);
    CHECK(++calls == 5 && record(1) == 6);
    std::sort(items.begin(), items.end(),
              [](const item &a, const item &b) { return a.value < b.value; });
    CHECK(items[0].value == 1 && items[2].value == 3);
    bool (*less)(const item &, const item &) = item::less;
    CHECK(less == item::less && less(items[0], items[1]));
    {
      holder<long> own;
      CHECK(own.value == 13 && own.get() == 27);
    }
  }
  CHECK(created == count && counter == 13 && space::read() == 11);
  CHECK(step() == 2 && values.size() == 3 && values[2] == 5);
  CHECK(table[1] == 7 && current == mode::on && object.value == 4);
  CHECK(state::count == 2 && calls == 6 && computed == 4);
  return errors;
}
