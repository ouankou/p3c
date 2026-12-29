// The file for the device has declarations of the global variables.
#include <cstdio>

struct point {
  static int count, limits[2];
  static const int dimensions = 3;
  static constexpr int origin = 4;
  int x;
};
int point::count = 5, point::limits[] = {6, 7};
const int point::dimensions;

template <typename T> struct cell {
  static T first;
  static T second;
};
template <typename T> T cell<T>::first = T(8);
template <typename T> T cell<T>::second = T(9);
template <> int cell<int>::second = 10;
template <typename T> T variable = T(3);
template <> int variable<int> = 25;
template <typename T> const T fixed = T(4);
template <> const long fixed<long> = 26;

namespace outer {
extern int declared;
int value = 11;
namespace {
int hidden = 12;
}
} // namespace outer
int outer::declared = 13;
namespace outer {
int continued = 35;
}

constexpr int size = 2;
const int constant = 14, *address = &constant;
extern const int exported;
const int exported = 15;
int items[size] = {16, 17}, unbounded[] = {18, 19, 20};
static int internal[size] = {21};
auto deduced = 22;
auto closure = [](int value) { return value + 1; };
struct {
  int member;
} unnamed = {23};
typedef struct {
  int member;
} named;
named object = {24};
int (*function)(int) = nullptr;
int &reference = items[1];

// Only one of the files runs these initializers.
static int calls;
int next() { return ++calls; }
struct counted {
  int value;
  counted() : value(next()) {}
};
const int first = next();
static int second = next();
namespace {
int third = next();
const counted fourth;
} // namespace
static counted fifth, sixth[2];
constexpr int count(int &number) { return ++number; }
const int seventh = count(calls);
const struct {
  int value;
} eighth = {next()};
enum { low, high } ninth = next() > 0 ? high : low;
struct finished {
  constexpr finished() {}
  ~finished() { std::printf("%d\n", ++calls); }
};
static finished last;
struct number {
  int value;
  ~number() { std::printf("%d %d\n", value, ++calls); }
};
static const number aggregate = {30};

// The parameters of a kernel need the names of types.
struct {
  int value;
} mapped = {31}, elements[2] = {{32}, {33}};

// Compilers can keep functions that nothing calls.
__attribute__((used)) static int read() { return second; }
struct command {
  const char *name;
  int (*run)();
};
__attribute__((used)) static constexpr command commands[] = {{"read", read}};
static const struct {
  int (*run)();
} actions[] = {{read}};
static int (*const action)() = read;

// The rest of the file uses the values of constants.
static constexpr int (*handler)() = read;
static_assert(handler != nullptr && commands[0].run == handler, "handler");
int handlers[sizeof(commands) / sizeof(*commands)] = {38};
static int &alias = calls;
static_assert(&alias == &calls, "alias");
int copies[exported] = {39};
extern constexpr int shared = 1;
static_assert(shared == 1, "shared");
template <int (*Run)()> struct caller {
  static int call() { return Run(); }
};
caller<handler> reading;

// Only the definition tells what these functions return.
static auto deduce() { return second; }
auto place() -> auto & { return second; }
using deduce_result = decltype(deduce());
deduce_result results[2] = {40, 41};
using place_result = decltype(place());
place_result placed = place();

// The program calls it once.
inline __attribute__((constructor)) void start() { results[0] += 2; }

static int answer() { return 36; }
inline int inlined = answer();
struct members {
  static inline int first = answer(), second = 37;
};
template <typename T> struct reader {
  T get() { return answer(); }
};
template struct reader<int>;
template <> char variable<char> = next();
template <> short cell<short>::second = next();

// Compilers create instances of templates for constants that need them.
template <typename T> static int token = answer();
template <typename T> int token<T *> = answer() + 1;
static constexpr int *tokens[] = {&token<int>, &token<int *>};
template <typename T> struct registry {
  static int entries;
};
template <typename T> int registry<T>::entries = answer() + 2;
static constexpr auto entries = &registry<int>::entries;

// Constant expressions can use some instances of these templates.
template <int N> static const int answers = N ? answer() : 3;
static_assert(answers<0> == 3, "answers");
const int first_answer = answers<1>;
template <int N> struct mixed {
  static const int value;
};
template <int N> const int mixed<N>::value = N ? answer() : 4;
static_assert(mixed<0>::value == 4, "mixed");

constexpr int twice(int value) { return 2 * value; }
const int known = twice(2), bytes = sizeof(next());
int counts[known] = {27}, sizes[bytes] = {28};

static int all() {
  int sum = 0;
  for (int i = 0; i < int(sizeof(unbounded) / sizeof(int)); ++i)
    sum += unbounded[i];
  return sum + point::count + point::limits[1] + point::dimensions +
         point::origin + cell<int>::first + cell<int>::second + variable<int> +
         variable<char> + int(fixed<long>) + outer::declared + outer::value +
         outer::hidden + constant + *address + exported + items[0] +
         internal[0] + deduced + closure(1) + unnamed.member + object.member +
         (function == nullptr) + reference + counts[0] + sizes[0];
}

int main() {
  int result = 0;
#pragma omp target map(tofrom : result)
  {
    result = size + mapped.value + elements[1].value + (ninth == high);
    mapped.value = 34;
  }
  std::printf("%d %d %d\n", result, mapped.value, all());
  std::printf("%d %d %d %d\n", outer::continued, commands[0].run(),
              actions[0].run(), action());
  std::printf("%d %d %d %d\n", inlined, members::first, members::second,
              reader<int>().get());
  std::printf("%d %d\n", variable<char>, cell<short>::second);
  std::printf("%d %d %d\n", *tokens[0], *tokens[1], *entries);
  std::printf("%d %d\n", answers<1>, mixed<1>::value);
  std::printf("%d %d %d %d\n", handlers[0], alias == calls,
              int(sizeof(copies) / sizeof(int)), shared + reading.call());
  std::printf("%d %d %d\n", results[0], results[1], placed + deduce());
  std::printf("%d %d %d %d %d %d %d %d %d\n", calls, first, second, third,
              fourth.value, fifth.value, sixth[1].value, seventh, eighth.value);
  return 0;
}
