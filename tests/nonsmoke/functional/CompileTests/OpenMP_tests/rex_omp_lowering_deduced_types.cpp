#include <cstdio>
#include <type_traits>
#include <vector>

// The lowered code has references and pointers to shared variables, and no
// `this`.  `decltype(x)` still means the type of the variable there.

static int twice(int value) { return 2 * value; }

static void copies() {
  int x = 1, sum = 0;
  int values[3] = {1, 2, 3};
  const long limit = 40;
  int (*function)(int) = twice;
  typedef short number;
  number small = 7;
#pragma omp parallel num_threads(1) shared(x, values, sum)
  {
    decltype(x) copy = x;
    copy += 5;
    decltype(values) others = {4, 5, 6};
    others[0] += copy;
    decltype(limit) same_limit = limit + 2;
    decltype(function) other_function = function;
    decltype(small) short_copy = small;
    decltype(short_copy) next = short_copy;
    next += 1;
    decltype(&x) pointer = &copy;
    *pointer += 1;
    decltype(x + 1L) wide = 1L << 40;
    std::vector<decltype(x)> several(3, copy);
    std::add_const<decltype(x)>::type constant = x;
    sum = copy + others[0] + same_limit + other_function(4) + next +
          sizeof(wide) + several[2] + constant;
  }
  std::printf("copies %d %d %d\n", x, values[0], sum);
}

static void references() {
  int x = 1;
  int &name = x;
#pragma omp parallel num_threads(1) shared(x, name)
  {
    decltype((x)) alias = x;
    alias += 10;
    decltype(name) other = name;
    other += 100;
    auto add = [](decltype(x) value) {
      value += 5;
      return value;
    };
    int result = add(x);
    std::printf("references %d %d\n", x, result);
  }
}

struct item {
  int first;
  long second;
};

static void parts() {
  item object = {1, 2};
  item *pointer = &object;
  int table[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int sum = 0;
#pragma omp parallel num_threads(1) shared(object, pointer, table, sum)
  {
    decltype(object) whole = object;
    whole.first += 1;
    decltype(object.first) first = object.first;
    first += 1;
    decltype(pointer->second) second = pointer->second;
    second += 1;
    decltype((object.first)) alias = object.first;
    alias += 20;
    decltype(table[0]) row = table[0];
    row[1] += 30;
    decltype(table) copy = {{7}, {8}};
    copy[0][0] += 1;
    sum = whole.first + first + second + row[1] + copy[0][0] + copy[1][0] +
          static_cast<decltype(object.second)>(3);
  }
  std::printf("parts %d %d %d\n", object.first, table[0][1], sum);
}

// Variables that are declared with a deduced type
static void captures() {
  int x = 3;
  decltype(x) y = 4;
  decltype(y) z = 5, w = 6;
  const decltype(x) fixed = 3;
  decltype((x)) alias = x;
  decltype(x) values[2] = {1, 2};
  int sum = 0;
#pragma omp parallel num_threads(1) shared(x, y, z, sum)
  {
    decltype(z) copy = z;
    decltype(y) *pointer = &copy;
    *pointer += x;
    sum = copy + y;
  }
  std::printf("shared %d %d %d %d\n", x, y, z, sum);
#pragma omp parallel num_threads(2) private(w) reduction(+ : sum, z)           \
    firstprivate(alias, values, y, fixed)
  {
    w = 1;
    alias += 5;
    values[1] += fixed;
    y += w;
    z += 1;
    sum += alias + values[1] + y;
  }
  std::printf("private %d %d %d %d %d\n", x, y, z, values[1], sum);
}

static long sum_of_loop;

static void orphaned(int n) {
  decltype(n) i;
#pragma omp for reduction(+ : sum_of_loop)
  for (i = 0; i < n; ++i)
    sum_of_loop += i;
}

template <typename T> static long loops() {
  T n = 40;
  long sum = 0;
#pragma omp parallel num_threads(3) reduction(+ : sum)
  {
#pragma omp for schedule(static, 3)
    for (decltype(sizeof(int)) i = 0; i < 40; ++i)
      sum += i;
#pragma omp for schedule(dynamic)
    for (decltype(sum) i = 40; i > 0; i -= 2)
      sum += i;
  }
  return sum + n;
}

static void loop_indices() {
  int n = 4;
  sum_of_loop = 0;
#pragma omp parallel num_threads(2)
  orphaned(10);
  long sum = 0;
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (decltype(n) i = 0; i < n; ++i)
    for (decltype(n) j = 0; j < n; ++j)
      sum += i * j;
  std::printf("loops %ld %ld %ld\n", sum_of_loop, loops<short>(), sum);
}

struct plain {
  int own = 2;
  int several[2] = {4, 5};
  static int number;
  int sum() {
    int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
    {
      decltype(this->own) copy = 5;
      decltype(own) other = 6;
      decltype(several) more = {7, 8};
      decltype(number) last = 9;
      copy += own;
      result += other + copy + more[1] + last;
    }
    return result;
  }
};
int plain::number = 1;

template <typename T> struct boxed {
  T own = T(2);
  T sum() {
    T result = T(0);
#pragma omp parallel num_threads(2) reduction(+ : result)
    {
      decltype(this->own) copy = T(5);
      decltype(own) other = T(6);
      result += other + copy + own;
    }
    return result;
  }
};

template <typename T> static T in_template(T value) {
  T result = T(0);
  decltype(value) other = value;
#pragma omp parallel num_threads(2) reduction(+ : result)
  {
    decltype(value) mine = value;
    mine += T(1);
    decltype(other) more = other;
    more += T(2);
    decltype((mine)) alias = mine;
    alias += T(3);
    auto add = [](decltype(value) one) -> decltype(value) {
      one += T(5);
      return one;
    };
#pragma omp barrier
    result += mine + more + value + other + add(value);
  }
  return 100 * value + result;
}

static int kind(int &) { return 1; }
static int kind(const int &) { return 2; }

constexpr int limit = 5;

// The specifier constexpr implies const.
template <typename T> static void constants() {
  constexpr T one = 1;
  constexpr T list[] = {1, 2};
  constexpr const T *pointer = nullptr;
  int kinds = 0;
#pragma omp parallel num_threads(2) reduction(+ : kinds)
  {
    decltype(one) copy = 2;
    decltype(list) copies = {3, 4};
    decltype(pointer) none = nullptr;
    decltype(limit) more = 6;
    constexpr T inner = 3;
    decltype(inner) last = 4;
    __typeof__(one) fourth = 5;
    __typeof__((list)) fifth = {6};
    __typeof__(limit) sixth = 8;
    kinds += kind(copy) + 10 * kind(copies[1]) + 100 * kind(more) +
             1000 * kind(last) + (none == pointer);
    kinds +=
        10000 * kind(fourth) + 100000 * kind(fifth[1]) + 1000000 * kind(sixth);
    kinds += 10000000 * (int)(sizeof(fifth) / sizeof(T));
  }
  std::printf("constants %d\n", kinds);
}

// Deduced types in arrays and in typedefs of the function around the region
static void composed() {
  item object = {1, 2};
  int x = 3;
  typedef decltype(x) number;
  typedef decltype(object.second) wide;
  int sum = 0;
#pragma omp parallel num_threads(2) firstprivate(object) reduction(+ : sum)
  {
    decltype(object.first) several[2] = {4, 5};
    decltype(&object.second) pointers[1] = {&object.second};
    number one = 6;
    wide two[2] = {7, 8};
    sum += several[1] + *pointers[0] + one + two[1] + sizeof(two);
  }
  std::printf("composed %d\n", sum);
}

typedef struct {
  int first;
} unnamed;

// Members of class templates with types that the template names
namespace space {
template <typename T> struct list {
  typedef int size_type;
  typedef T value_type;
  typedef T row[2];
  typedef T (*function)(T);
  struct node {
    T value;
    typedef long deep;
    deep wide() { return 4; }
  };
  T value;
  row both;
  size_type size() const { return 3; }
  value_type get() const { return value; }
  row &values() { return both; }
  node first() { return {value}; }
  static value_type same(value_type other) { return other; }
  function call() { return &same; }
  int sizes() {
    int sum = 0;
    list &other = *this;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    {
      decltype(this->size()) count = size();
      decltype(other.get()) copy = other.get();
      sum += count + copy;
    }
    return sum;
  }
};
} // namespace space

static void results() {
  space::list<long> own = {2, {4, 5}};
  unnamed object = {6};
  std::vector<int> numbers(4, 3);
  int sum = 0;
#pragma omp parallel num_threads(2) firstprivate(own) reduction(+ : sum)
  {
    decltype(own.size()) count = own.size();
    decltype(own.get()) value = own.get();
    decltype(own.values()) row = own.values();
    decltype(own.first()) node = own.first();
    decltype(own.first().wide()) deep = 1;
    decltype(own.call()) function = own.call();
    decltype(own.get()) several[2] = {1, 2};
    decltype(numbers.size()) elements = numbers.size();
    decltype(numbers.begin()) position = numbers.begin();
    decltype(object) other = object;
    const decltype(own.size()) *pointer = &count;
    row[1] += 1;
    sum += count + value + own.both[1] + node.value + deep + function(7) +
           several[1] + elements + *position + other.first + *pointer +
           sizeof(several) + sizeof(count);
  }
  std::printf("results %d %d\n", sum, own.sizes());
}

int main() {
  copies();
  references();
  parts();
  captures();
  loop_indices();
  std::printf("members %d %d %g\n", plain().sum(), boxed<int>().sum(),
              boxed<double>().sum());
  constants<int>();
  composed();
  results();
  std::printf("templates %d %g\n", in_template(2), in_template(0.5));
  return 0;
}
