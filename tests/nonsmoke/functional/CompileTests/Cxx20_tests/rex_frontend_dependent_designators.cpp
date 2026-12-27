// Designated initializers of dependent types.
struct point {
  int x;
  int y[2];
  struct {
    int z;
  } in;
};
template <typename T> int sum(T t) { return t.x + t.y[1] + t.in.z; }
template <typename T> int all() {
  return sum(T{.x = 1, .y = {2, 3}, .in = {.z = 4}});
}
template <typename T> int some(int v) {
  T t = {.x = v, .in = {4}};
  return sum<T>({.x = v}) + sum(t);
}
template <typename T> struct holder {
  T value;
  static holder make(int x) { return holder{.value = {.x = x}}; }
};
template <typename T> int elements() {
  T array[2] = {{.x = 1}, {.y = {1, 2}}};
  return array[0].x + array[1].y[1];
}
template <typename T> T local(T v) {
  struct pair {
    T first, second;
  };
  return pair{.first = 0, .second = v}.second;
}

int main() {
  return all<point>() - 8 + some<point>(1) - 6 +
         holder<point>::make(3).value.x - 3 + elements<point>() - 3 +
         local(1) - 1;
}
