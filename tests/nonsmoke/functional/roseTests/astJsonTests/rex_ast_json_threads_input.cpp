namespace lib {
template <class T, int N> struct box {
  T items[N];
  T get(int index) const { return items[index]; }
  static constexpr int size = N;
};
struct item {
  int number;
  double weight;
  int plus(int other) const { return number + other; }
};
enum class color { red, green };
typedef int (*function)(int);
inline int twice(int number) { return 2 * number; }
} // namespace lib

int table[3][4] = {{1, 2}, {3}};

// Every kind of literal asks Sage for its type.
double literals() {
  double sum = 1 + 2u + 3l + 4ul + 5ll + 6ull + 7.0f + 8.0 + 9.0l;
  sum += 'a' + L'b' + u'c' + U'd' + "e"[0] + true;
  return sum;
}

int work(int count, const double *values, const lib::item &item) {
  const lib::box<int, 3> numbers{{1, 2, 3}};
  const lib::box<double, 2> weights{{1.5, 2.5}};
  auto add = [&](int number) { return number + count + numbers.get(1); };
  int lib::item::*member = &lib::item::number;
  int (lib::item::*plus)(int) const = &lib::item::plus;
  const lib::function function = lib::twice;
  int sum = (item.*plus)(3) + item.*member + function(4);
  for (int i = 0; i < count; ++i) {
    sum += values[i] > weights.get(0) ? add(i) : table[i % 3][i % 4];
    if (i % 2 == 0)
      continue;
    sum -= static_cast<int>(lib::color::green) + lib::box<int, 3>::size;
  }
  switch (sum) {
  case 0:
    return int(sizeof(lib::item));
  default:
    break;
  }
#pragma omp parallel for reduction(+ : sum) schedule(static, 4) if (count > 2)
  for (int i = 0; i < count; i++)
    sum += i * table[1][0];
  return sum;
}

int main() {
  const double values[] = {1, 2, 3, 4};
  const lib::item item = {5, 6.0};
  return work(4, values, item) != 56 || literals() != 541.0;
}
