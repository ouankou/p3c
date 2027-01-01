// The outlined function gets a file of its own. Constant expressions of that
// file need the values of constants that other files can use, too, and both
// files need the classes of unnamed namespaces. The program still has one of
// each object.
#include <vector>

static int errors = 0;
#define CHECK(condition) errors += (condition) ? 0 : 1

struct sizes {
  static const int rows;
  static const int columns = 2;
  static const int *const address;
};
extern const int extent;
const int extent = 4;
extern const int wide = 3, *const to_wide = &wide;
const int sizes::rows = 3;
const int sizes::columns;
const int *const sizes::address = &sizes::rows;
static_assert(extent == 4 && wide == 3 && sizes::rows == 3, "");
int table[sizes::rows][sizes::columns] = {{1, 2}, {3, 4}, {5, 6}};
enum kind { small = extent, big = sizes::rows * 10 };
struct point {
  int x, y;
  constexpr point(int x, int y) : x(x), y(y) {}
};
extern constexpr point origin(5, 6);
static_assert(origin.x == 5, "");
const point *to_origin = &origin;
int object = 7;
int &same = object;
template <int n> struct box {
  int get() const { return n; }
};
box<extent> four;
const int *first = &extent, *second = &sizes::rows, *third = &sizes::columns;

namespace {
struct hidden {
  static int count;
  int value;
  hidden(int value);
  ~hidden();
  int get() const;
  static int next();
  struct part {
    int more() const;
  };
  template <typename T> T add(T n) const;
};
template <typename T> struct holder {
  T value;
  T *get();
};
int plain();
extern int variable;
enum choice { few = 2, many = 9 };
} // namespace
int hidden::count = 0;
hidden::hidden(int value) : value(value) { ++count; }
hidden::~hidden() { --count; }
int hidden::get() const { return value; }
int hidden::next() {
  static int calls = 0;
  return ++calls;
}
int hidden::part::more() const { return count * 100; }
template <typename T> T hidden::add(T n) const { return value + n; }
template <typename T> T *holder<T>::get() { return &value; }
namespace {
int plain() { return 40; }
int variable = 5;
} // namespace

// What needs these classes belongs to this file, too.
hidden global(6);
std::vector<int (*)(hidden *)> functions;
extern const choice chosen = many;
int numbers[chosen] = {5, 6};
int take(hidden *h) {
  static int calls = 10;
  return h->value + ++calls;
}
hidden make(int n) { return hidden(n * 2); }
struct user {
  int use(hidden *h);
  int own() { return 1; }
};
int user::use(hidden *h) { return h->get() + 1; }
holder<hidden *> held = {&global};

int main() {
  int sum = 0;
  user one;
  CHECK(hidden::next() == 1 && take(&global) == 17);
#pragma rose_outline
  {
    int local[extent] = {1, 1, 1, 1};
    for (int i = 0; i < extent; ++i)
      sum += local[i];
    CHECK(sum == 4 && table[2][1] == 6 && small == 4 && big == 30);
    CHECK(four.get() == 4 && box<wide>().get() == 3);
    CHECK(first == &extent && second == &sizes::rows);
    CHECK(third == &sizes::columns && sizes::address == second);
    CHECK(to_wide == &wide && to_origin == &origin && origin.y == 6);
    same += 1;
    CHECK(object == 8 && &same == &object);

    hidden h(8);
    CHECK(h.get() == 8 && h.add(2) == 10 && hidden::count == 2);
    CHECK(hidden::next() == 2 && hidden::part().more() == 200);
    CHECK(plain() == 40 && ++variable == 6);
    CHECK(take(&global) == 18 && make(3).value == 6);
    CHECK(one.use(&h) == 9 && one.own() == 1);
    functions.push_back(take);
    CHECK(functions[0](&h) == 21 && numbers[1] == 6 && chosen == many);
    (*held.get())->value = 60;
  }
  CHECK(global.value == 60 && take(&global) == 74 && functions.size() == 1);
  CHECK(functions[0] == take && hidden::count == 1 && hidden::next() == 3);
  CHECK(variable == 6 && object == 8);
  return errors;
}
