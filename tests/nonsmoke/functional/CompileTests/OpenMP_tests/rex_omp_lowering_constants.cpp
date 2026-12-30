// Regions use constants of the functions around them where only a constant is
// allowed: in the bounds of arrays, in template arguments, in the labels of a
// switch, in the values of enumerators and of other constants.

#include <array>
#include <cstdio>

template <int N> struct Holder {
  int values[N];
  int get() const { return N + (int)sizeof values; }
};

struct Point {
  int x, y;
};

enum class Level : unsigned char { low, high = 7 };

namespace library {
const int width = 3;
struct Box {
  static constexpr int depth = 4;
};
} // namespace library

template <int N> int get() { return N * 10; }
template <class T> int size(T) { return (int)sizeof(T); }
int overload(int) { return 1; }
int overload(long) { return 2; }
int overload(unsigned char) { return 3; }
int overload(double) { return 4; }
int overload(Level) { return 5; }
int address(const int &value) { return value; }

const int global = 9;
template <const int &V> int read() { return V; }
template <auto &V> const int *find() { return &V; }
template <const int &V> struct Reference {
  static const int *get() { return &V; }
};

int places(int sum) {
  const int n = 2;
#pragma omp parallel num_threads(1)
  {
    int values[n] = {1, 2}, matrix[n][n + 1] = {{3}, {4}};
    Holder<n> holder = {{5}};
    enum { one = n - 1, both = one | n };
    static_assert(both == 3, "");
    constexpr int square = n * n;
    if constexpr (n > 1)
      sum += 100;
    switch (sum % 5) {
    case n:
      sum += 1;
      break;
    case n + 1 ... square:
      sum += 2;
      break;
    default:
      sum += 3;
    }
    auto shift = [](int value) { return value << n; };
    int (*rows)[n] = new int[3][n];
    rows[2][n - 1] = 6;
    sum += values[1] + matrix[1][0] + holder.get() + both + square + shift(1) +
           get<n>() + rows[2][1] + (int)sizeof(int[n]);
    delete[] rows;
  }
  return sum;
}

// The initializers keep their meaning in other expressions.
int values(int sum) {
  const int a = 2 + 3, b = a - 1;
  constexpr int c = b * a - 1;
  const int d{c};
  const unsigned char byte = 'a';
  const long number = 7 / 2;
  const double half = 1 / 2.0;
  const Level level = Level::high;
  int list[] = {1, 2, 3, 4};
  const int length = sizeof(list) / sizeof(list[0]);
#pragma omp parallel num_threads(1)
  {
    int items[length] = {};
    sum += a * b + 10 - b + 100 / a % a + (a << 1) - -b + get<d - c + 1>();
    sum += overload(byte) + size(byte) + overload(number) + size(number);
    sum += overload(half) + (int)(half * 4) + overload(level) + (int)level;
    for (int i = 0; i < length; ++i)
      sum += list[i] + items[i];
  }
  return sum;
}

// These have values that only the compiler knows.
int evaluated(int sum) {
  constexpr int list[] = {2, 3};
  constexpr Point point = {4, 5};
  constexpr std::array<int, 3> array = {6, 7, 8};
#pragma omp parallel num_threads(1)
  {
    int values[list[1]] = {}, others[point.y] = {}, items[array.size()] = {};
    sum += (int)(sizeof values + sizeof others + sizeof items) +
           get<point.x>() + list[sum % 2] + array[sum % 3];
  }
  return sum;
}

int types(int sum) {
  const int n = 2;
  struct Local {
    int values[n];
    int get() { return n * 10 + (int)sizeof values; }
  };
  typedef int Row[n];
  Local outer = {{1, 2}};
  int matrix[n + 1][n] = {{1}, {2}, {3}};
#pragma omp parallel num_threads(1)
  {
    Local inner = {{3, 4}};
    Row row = {5, 6};
    int (&last)[n] = matrix[n];
    last[1] = row[1];
    sum += inner.get() + outer.get() + inner.values[n - 1];
  }
  return sum + matrix[2][1];
}

// Other variables with the same names, and uses of the variables themselves
int names(int sum) {
  using namespace library;
  const int wide = width + Box::depth;
  const int size = 2;
  const int *pointer = &size;
  const int changing = sum + 1;
#pragma omp parallel num_threads(1)
  {
    int width = 50, values[wide] = {width};
    sum += values[0] + (int)sizeof values + address(size) + changing;
    sum += pointer == &size ? 10 : 20;
  }
  return sum;
}

// These template arguments are the variables, not their values.
int references(int sum) {
  static const int n = 2;
  static constexpr int m = 3;
  sum += read<n>() + (Reference<n>::get() == &n) + (find<m>() == &m);
#pragma omp parallel num_threads(1)
  {
    int values[n + m] = {4};
    sum += values[0] + (int)sizeof values + get<n>() + get<m - n>();
    sum += read<global>() + *Reference<global>::get();
  }
  return sum + read<m>();
}

// The size of a type can depend on variables that change later.
template <class T> int sizes(int n) {
  typedef int Row[n];
  int list[n], matrix[2][3], sum = 0;
  const int k = 4;
  const int bytes = sizeof(int[n]), row = sizeof(Row), size = sizeof list;
  const int nested = sizeof(int[2][n]), pointer = sizeof(int (*)[n]);
  const int rows = sizeof(matrix) / sizeof(matrix[0]), same = sizeof(int[k]);
  const int other = sizeof(decltype(n)), dependent = sizeof(T[n]);
  const int fixed = sizeof(T[k]), aligned = alignof(T);
  ++n;
#pragma omp parallel num_threads(1)
  {
    char values[fixed] = {1}, others[rows + aligned] = {2}, last[same] = {3};
    sum += bytes + row * 2 + size * 3 + nested * 5 + pointer + other * 7;
    sum += dependent * 11 + values[0] + others[0] + last[0];
    sum += (int)(sizeof values + sizeof others + sizeof last);
  }
  return sum;
}

int directives(int sum) {
  const int n = 2;
  int list[n * n] = {1, 2, 3, 4};
#pragma omp parallel for num_threads(n - 1) schedule(static, n) collapse(n)    \
    reduction(+ : sum)
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      sum += list[i * n + j] + get<n>();
#pragma omp parallel num_threads(1) shared(n, sum, list) default(none)
#pragma omp single
  {
#pragma omp task shared(sum)
    {
      int values[n] = {7};
      sum += values[0] + n;
    }
#pragma omp taskwait
#pragma omp taskloop shared(sum, list) grainsize(n)
    for (int i = 0; i < n * n; ++i) {
      int values[n] = {i, list[i]};
      sum += values[n - 1];
    }
#pragma omp parallel num_threads(1) firstprivate(n)
    {
      const int m = n + 1;
#pragma omp parallel num_threads(1)
      sum += (int)sizeof(Holder<m>) + n;
    }
  }
#pragma omp parallel sections num_threads(1) shared(sum)
  {
#pragma omp section
    sum += get<n>();
#pragma omp section
    {
      int values[n] = {8};
      sum += values[0];
    }
  }
  return sum;
}

template <int M, class T> int instance(T sum) {
  const int n = M * 2;
  const T start = 5;
  constexpr int m = n + 1;
  int matrix[n][m];
  matrix[1][m - 1] = 7;
#pragma omp parallel num_threads(1)
  {
    int values[n];
    values[n - 1] = 2;
    Holder<m> holder = {{1}};
    sum += values[n - 1] + holder.get() + get<n>() + matrix[1][n] + start;
    static_assert(n == M + M, "");
    switch ((int)sum % 3) {
    case M - M:
      sum += overload(start);
      break;
    default:
      sum += n;
    }
#pragma omp single
#pragma omp task shared(sum)
    {
      T items[n];
      items[0] = sizeof items;
      sum += items[0] + get<n + m>();
    }
  }
  return (int)sum;
}

struct Counter {
  static constexpr int base = 2;
  int total = 1;
  int inside(int sum) {
    const int n = base + 1;
#pragma omp parallel num_threads(1)
    {
      Holder<n> holder = {{2}};
      sum += holder.get() + total + n;
    }
    return sum;
  }
  int outside(int sum);

private:
  static constexpr int secret = 6;
};

int Counter::outside(int sum) {
  const int n = secret;
#pragma omp parallel num_threads(1)
  {
    int values[n] = {1};
    sum += (int)sizeof values + n + total;
  }
  return sum;
}

// The lambda doesn't capture the constant, so it has only the value.
int in_lambda(int sum) {
  const int limit = 3;
  auto count = [](int n) {
    int total = 0;
#pragma omp parallel reduction(+ : total) num_threads(2)
    total += limit + n;
    return total;
  };
  return sum + count(1);
}

int main() {
  std::printf("%d %d %d\n", places(1), values(1), evaluated(1));
  std::printf("%d %d %d\n", types(1), names(1), directives(1));
  std::printf("%d %d\n", instance<2>(1), instance<3>(1L));
  std::printf("%d %d %d\n", references(1), sizes<short>(3), sizes<long>(2));
  Counter counter;
  std::printf("%d %d %d\n", counter.inside(1), counter.outside(1),
              in_lambda(1));
}
