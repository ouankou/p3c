// The type in `T(x)` and `T{x}` is a single word: `unsigned`, not `unsigned
// int`.  The control flow goes on behind a type trait, which evaluates nothing.
typedef unsigned number;

struct point {
  unsigned x, y;
  point(unsigned a = unsigned()) : x(unsigned(a)), y(unsigned{a}) {}
};

template <class T> unsigned sum(T x) {
  return unsigned(x) + unsigned() + unsigned{1} + number(x);
}

template <class T> auto conditional(T x) -> decltype(unsigned(x)) {
  return x > 0 ? unsigned(x) : unsigned(-x);
}

template <unsigned N = unsigned(3)> struct size {
  enum { value = unsigned(N) };
};

unsigned array[unsigned(3)];

int traits() {
  int result = 0;
  if (__is_same(unsigned, number))
    result += 1;
  result += __is_class(point) ? 2 : 0;
  point first(4);
  auto twice = [](unsigned value) { return value * 2; };
  return result + int(twice(first.x) + point(5).y);
}

int main() {
  unsigned *pointer = new unsigned(7);
  unsigned value = *pointer + unsigned('a' - 'b' + 2) + (unsigned)3 +
                   static_cast<unsigned>(4);
  delete pointer;
  if (value != 15 || sum(2) != 5 || conditional(-6L) != 6)
    return 1;
  if (size<>::value + size<unsigned(4)>::value != 7 || traits() != 16)
    return 2;
  return sizeof(array) == 3 * sizeof(unsigned) ? 0 : 3;
}
