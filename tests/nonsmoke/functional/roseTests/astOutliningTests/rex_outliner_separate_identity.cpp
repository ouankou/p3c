// The outlined function gets a file of its own. Constants, inline functions,
// constructors and templates that both files have lead to the same functions
// and objects of this file, as do pointers to members of unnamed namespaces.
#include "rex_outliner_separate_identity.h"

static int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1

typedef int (*function)();
static int next() { return 7; }
static int count() {
  static int calls = 0;
  return ++calls;
}
static int number = 1;
static const int fixed = 3;

inline constexpr function kept = &next;
inline constexpr int *place = &number;
inline constexpr const int *to_fixed = &fixed;
struct entry {
  function one;
  int two;
};
inline constexpr entry entries[] = {{next, 1}, {nullptr, 2}};
static constexpr function pick() { return next; }
inline constexpr function picked = pick();
static constexpr function again = header_inline;
template <typename T> constexpr function of_type = next;
struct constants {
  static constexpr function member = next;
};
template <typename T> struct constants_of {
  static constexpr function member = next;
};

// The initializers of constructors
struct object {
  function first, second = next;
  const int *constant;
  int calls, added;
  object() : first(next), constant(&fixed), calls(count()), added(++number) {}
};
struct derived : object {
  function third;
  derived();
};
inline derived::derived() : third(header_next) {}
template <typename T> struct object_of {
  function first;
  object_of() : first(next) {}
};
inline function by_default(function value = next) { return value; }

// Instances with such arguments are the same in both files, too.
template <function F> struct holder {
  static int count;
  static int calls() {
    static int calls = 0;
    return ++calls;
  }
};
template <function F> int holder<F>::count = 0;
template <typename T> static int counted(T n) {
  static int calls = 0;
  return (int)n + ++calls;
}
template <typename T> static int counted() {
  static int calls = 50;
  return ++calls;
}
struct point {
  int x;
};
static point operator+(const point &a, const point &b) {
  static int calls = 0;
  return point{a.x + b.x + ++calls};
}

// Without a written initializer, too
struct created {
  static int all;
  int n;
  created() : n(++all) {}
};
int created::all = 0;
static const created first_created;
const created second_created;
static const created list_created[2];

namespace {
struct base {
  virtual ~base() {}
};
class hidden : public base {
  int secret() const { return 3; }

public:
  int value = 5;
  int get() const { return value; }
  int counted() const {
    static int calls = 0;
    return ++calls;
  }
  static int make() { return 6; }
  static auto closed() { return &hidden::secret; }
};
int plain() { return 4; }
int hidden_number = 8;
const created hidden_created;
} // namespace
namespace space {
namespace {
struct hidden {
  int get() const { return 50; }
};
int plain() { return 40; }
} // namespace
} // namespace space
typedef int (hidden::*method)() const;
static constexpr method kept_method = &hidden::get;
inline constexpr function kept_plain = plain;
template <method F> bool is(method value) { return value == F; }
hidden one;
base *known = &one;

// A copy of a function or a table would have other classes and lambdas.
static base *made = nullptr;
static bool make_local() {
  struct local : base {};
  const bool is_local = dynamic_cast<local *>(made) != nullptr;
  if (made == nullptr)
    made = new local;
  return is_local;
}
static function get_lambda() {
  return [] { return 5; };
}
static const function table[] = {[] {
  static int calls = 0;
  return ++calls;
}};

int main() {
  const function in_type = of_type<int>, in_default = by_default();
  const object before;
  const object_of<int> before_of;
  const method to_get = &hidden::get;
  const auto to_closed = hidden::closed();
  const auto to_other = &space::hidden::get;
  const function to_make = &hidden::make;
  const function to_header = header_next, to_plain = plain;
  const char *const name = header_name;
  const created *const created_list = list_created;
  ++holder<next>::count;
  holder<next>::calls();
  counted(1);
  counted<int>();
  header_count(1);
  header_count(1.0);
  header_counted(1);
  one.counted();
  make_local();
  table[0]();
  const function to_lambda = get_lambda();
  point sum = point{1} + point{2};
#pragma rose_outline
  {
    CHECK(kept == next && kept == picked && kept == entries[0].one);
    CHECK(place == &number && to_fixed == &fixed);
    CHECK(in_type == of_type<int> && in_default == by_default());
    CHECK(constants::member == next && constants_of<int>::member == next);

    object after;
    derived last;
    CHECK(after.first == before.first && after.second == before.second);
    CHECK(after.constant == before.constant && after.constant == &fixed);
    CHECK(after.calls == 2 && last.calls == 3);
    CHECK(before.added == 2 && after.added == 3 && number == 4);
    CHECK(object_of<int>().first == before_of.first);
    CHECK(last.third == to_header);

    CHECK(holder<next>::count == 1 && holder<next>::calls() == 2);
    CHECK(counted(1) == 3 && counted(1.0) == 2 && counted<int>() == 52);
    sum = sum + sum;
    CHECK(sum.x == 10);
    CHECK(first_created.n == 1 && second_created.n == 2);
    CHECK(created_list == list_created && list_created[1].n == 4);
    CHECK(hidden_created.n == 5 && created::all == 5);

    CHECK(to_get == &hidden::get && to_get == kept_method);
    CHECK(is<&hidden::get>(to_get) && (one.*to_get)() == 5);
    CHECK(to_closed == hidden::closed() && to_other == &space::hidden::get);
    CHECK(to_make == &hidden::make && to_plain == kept_plain);
    CHECK(dynamic_cast<hidden *>(known) == &one && one.counted() == 2);
    CHECK(plain() == 4 && space::plain() == 40 && ++hidden_number == 9);

    CHECK(make_local() && to_lambda == get_lambda() && table[0]() == 2);

    CHECK(header_static == to_header && header_inline == to_header);
    CHECK(header_class::member == to_header && is_header_next(to_header));
    CHECK(again == to_header && name == header_name);
    CHECK(header_count(1) == 3 && header_count(1.0) == 13);
    CHECK(header_counted(1) == 23 && header_space::hidden::make() == 4);
    CHECK(header_space::hidden().get() == 5);
  }
  CHECK(count() == 4 && counted(1) == 4);
  CHECK(header_count(1) == 4 && hidden_number == 9 && one.counted() == 3);
  CHECK(make_local() && table[0]() == 3);
  delete made;
  return errors;
}
