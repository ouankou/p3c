// A structured binding declared by a range-based for over a dependent range
// has no initializer until instantiation: the range element initializes it.
struct P {
  int a;
  int b;
};

template <typename T> int sum(T &ps) {
  int s = 0;
  for (auto [x, y] : ps)
    s += x + y;
  for (auto &[x, y] : ps)
    x = y;
  for (const auto &[x, y] : ps)
    s += x - y;
  auto f = [&]() {
    int t = 0;
    for (auto [x, y] : ps)
      t += x * y;
    return t;
  };
  return s + f();
}

int main() {
  P ps[2] = {{1, 2}, {3, 4}};
  auto g = [](auto &r) {
    int t = 0;
    for (auto [x, y] : r)
      t += x + y;
    return t;
  };
  return sum(ps) == 30 && g(ps) == 12 ? 0 : 1;
}
