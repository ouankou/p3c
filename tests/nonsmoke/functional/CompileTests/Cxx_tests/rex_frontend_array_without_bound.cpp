// The types of the elements of arrays whose bound comes from the initializer
auto rex_lambda = [](int x) { return x + 1; };

struct rex_part {
  int first, second;
  struct inner {
    int x;
  };
  int get() const { return first; }
};

enum class rex_color { red = 1, green };

template <typename T> struct rex_box {
  struct inner {
    T x;
  };
  T first, second;
  int sum(int n);
  template <typename... R> static T all(T value, R... rest);
};

template <typename V> int rex_box<V>::sum(int n) {
  inner plain[] = {{V(1)}, {V(n)}};
  typename rex_box::inner named[] = {{first}, {second}};
  const typename rex_box<V>::inner whole[] = {{V(4)}};
  V rex_box::*const members[] = {&rex_box::first, &rex_box::second};
  rex_box *const objects[] = {this, this, this};
  int result = plain[1].x + named[1].x + whole[0].x + this->*members[0];
  return result + objects[2]->second;
}

template <typename T>
template <typename... R>
T rex_box<T>::all(T value, R... rest) {
  const T values[] = {value, T(rest)...};
  T result = 0;
  for (const T &each : values)
    result += each;
  return result;
}

extern int rex_numbers[];
int rex_numbers[] = {1, 2, 3};

static int rex_rows(const int rows[][2], int (*functions[])(int)) {
  return rows[1][0] + functions[0](1);
}

static int rex_twice(int x) { return 2 * x; }

int main() {
  decltype(rex_lambda) lambdas[] = {rex_lambda, rex_lambda};
  if (lambdas[1](2) != 3)
    return 1;
  int n = 5;
  const decltype(n) copies[] = {n, 2 * n};
  if (copies[1] != 10)
    return 2;
  rex_part::inner inners[] = {{1}, {2}};
  int rex_part::*const members[] = {&rex_part::first, &rex_part::second};
  int (rex_part::*const functions[])() const = {&rex_part::get};
  rex_part part = {3, 4};
  if (part.*members[1] + (part.*functions[0])() + inners[1].x != 9)
    return 3;
  enum rex_color colors[] = {rex_color::red, rex_color::green};
  if (colors[1] != rex_color::green)
    return 4;
  struct {
    int x;
  } unnamed[] = {{6}, {7}};
  int rows[][2] = {{1, 2}, {3, 4}};
  int (*calls[])(int) = {rex_twice};
  if (rex_rows(rows, calls) + unnamed[1].x + rex_numbers[2] != 15)
    return 5;
  rex_box<int> box = {5, 6};
  if (box.sum(10) != 10 + 6 + 4 + 5 + 6)
    return 6;
  return rex_box<long>::all(1, 2, 3) == 6 ? 0 : 7;
}
