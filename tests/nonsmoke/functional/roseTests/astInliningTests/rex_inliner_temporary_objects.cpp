// A temporary object lives until the end of its statement. The statements of
// an inlined function run in front of that statement, or behind an object that
// is created ahead of the call. So the call stays if there is such an object.
#include <stdio.h>

static int failures = 0, destroyed = 0;

static void check(int number, int value, int expected) {
  if (value != expected) {
    printf("%d: %d instead of %d\n", number, value, expected);
    ++failures;
  }
  destroyed = 0;
}

struct guard {
  int value;
  explicit guard(int number) : value(number) {}
  guard(const guard &other) : value(other.value) {}
  ~guard() {
    ++destroyed;
    value = -7;
  }
  int get() const { return value; }
  const int &refer() const { return value; }
};
struct converted {
  int value;
  converted(int number) : value(number) {}
  ~converted() { ++destroyed; }
};
struct plain {
  int value;
  int get() const { return value; }
};

static int zero() { return 0; }
static int count() { return destroyed; }
static int add(int number) { return number + 100 * destroyed; }
static int read(const int &number) { return number + 100 * destroyed; }
static int take(const guard &object) { return object.value; }
static int copy(guard object) { return object.value + 100 * destroyed; }
static int convert(const converted &object) { return object.value; }
static guard make(int number) { return guard(number); }
static const guard &same(const guard &object) { return object; }

int main() {
  // Objects that are created ahead of the call
  int z = (guard{1}, zero(), destroyed);
  check(1, z, 0);
  z = guard{1}.value && count() == 0;
  check(2, z, 1);
  z = guard{0}.value || count() == 0;
  check(3, z, 1);
  z = guard{1}.value ? count() : 5;
  check(4, z, 0);
  z = guard{1}.value << count();
  check(5, z, 1);
  int list[] = {guard{1}.value, count()};
  check(6, list[1], 0);
  z = 0;
  if (guard{1}.value && count() == 0)
    z = 1;
  check(7, z, 1);
  z = 0;
  for (int i = 0; guard{i}.value < 3 && count() < 9; ++i)
    z += i;
  check(8, z, 3);
  z = (count(), guard{1}, destroyed);
  check(9, z, 0);

  // Arguments
  z = add(guard{1}.value);
  check(10, z, 1);
  z = (take(guard{1}), destroyed);
  check(11, z, 0);
  z = (convert(5), destroyed);
  check(12, z, 0);
  z = read(guard{2}.refer());
  check(13, z, 2);
  z = add((guard{1}, 2));
  check(14, z, 2);
  z = copy(guard{guard{3}.value});
  check(15, z, 3);

  // The object of a member function, and objects that a function returns
  z = guard{1}.get();
  check(16, destroyed, 1);
  z = same(guard{4}).get();
  check(17, z, 4);
  make(3);
  check(18, destroyed, 1);
  guard made = make(5);
  check(19, made.value + destroyed, 5);

  // These calls can be inlined: the object is a variable or the parameter, has
  // no destructor with an effect, or isn't created by the running program.
  z = copy(guard{3});
  check(20, z, 3);
  z = made.get() + take(made) + (zero(), destroyed);
  check(21, z, 10);
  z = plain{4}.get() + (plain{3}, zero());
  check(22, z, 4);
  z = sizeof(guard{1}) != 0 ? count() : 3;
  check(23, z, 0);
  auto *allocated = new guard(5);
  z = allocated->get() + take(*allocated);
  delete allocated;
  check(24, z * 10 + destroyed, 101);
  return failures;
}
