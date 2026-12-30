struct point {
  int x, y;
};
int main() {
  point p = {3, 4};
  int s = 0;
#pragma omp target map(tofrom : s) map(to : p)
  {
    auto [x, y] = p;
    s = x * y;
  }
  return s - 12;
}
