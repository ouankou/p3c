template <typename T> int product(T object) {
  auto [x, y] = object;
  int s = 0;
#pragma omp parallel num_threads(1)
  s = x * y;
  return s;
}
struct point {
  int x, y;
};
int main() { return product(point{3, 4}) - 12; }
