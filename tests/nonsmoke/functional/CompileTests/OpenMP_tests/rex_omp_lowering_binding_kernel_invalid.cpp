struct point {
  int x, y;
};
int main() {
  point p = {3, 4};
  auto &[x, y] = p;
  int s = 0;
#pragma omp target map(tofrom : s)
  s = x * y;
  return s - 12;
}
