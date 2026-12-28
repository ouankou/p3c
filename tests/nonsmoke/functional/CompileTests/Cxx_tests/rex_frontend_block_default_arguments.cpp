// Every block can declare a function with default arguments of its own.
int plain(int value = 1);
int first() {
  int plain(int value = 2);
  return plain();
}
int second() {
  extern int plain(int value = 3), sum(int x, int y = 40);
  {
    int plain(int value), sum(int x = 5, int y = 60);
    if (sum() != 65)
      return -1;
  }
  int sum(int x = 7, int y);
  return plain() + sum();
}
int third() { return plain(); }

template <typename T> T generic(T start) {
  T plain(T value = 8);
  T more(T value = 9);
  return start + plain() + more();
}
template <int N> int constant() {
  int plain(int value = N), more(int value = N + 1);
  return plain() * more();
}

// Functions that a statement declares together with others
template <typename T> struct box {
  T get(T x) {
    int k = 1, more(int value), *p = &k, sum(int x, int y = 5), last = 0;
    return x + k * more(2) + *p + sum(1) + last;
  }
};
template <typename T> int nested(T x) {
  auto f = [](T y) {
    int more(int), a = 1, plain(int);
    return more(y) + a + plain(2);
  };
  for (int i = 0, j = 2; i < j; ++i)
    x += i;
  return f(x);
}

namespace space {
struct shape {
  int area(int width = 10);
  friend int befriended(int, int);
};
int shape::area(int width) {
  int befriended(int a = 11, int b = 12);
  return width * befriended();
}
int befriended(int a, int b) { return a + b; }
int befriended(int a, int b);
} // namespace space

int plain(int value) { return value; }
int sum(int x, int y) { return x + y; }
int more(int value) { return 100 * value; }

int main() {
  if (first() != 2 || second() != 50 || third() != 1 || plain() != 1)
    return 1;
  if (generic(0) != 908 || constant<2>() != 600 || constant<3>() != 1200)
    return 2;
  if (box<int>().get(1) != 208 || box<long>().get(2) != 209 ||
      nested(2) != 303 || nested(3L) != 403)
    return 3;
  return space::shape().area() == 230 ? 0 : 4;
}
