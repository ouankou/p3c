#include <cstdio>
struct Pair {
  int a = 0, b = 0;
};
int main() {
  Pair p;
  double grid[2][2] = {};
  int i;
  int &alias = i;
#pragma omp parallel for lastprivate(p, grid)
  for (int k = 0; k < 6; ++k) {
    p.a = k;
    p.b = 2 * k;
    for (int r = 0; r < 2; ++r)
      for (int c = 0; c < 2; ++c)
        grid[r][c] = k + r * 2 + c;
  }
#pragma omp parallel for lastprivate(i)
  for (i = 3; i < 17; i += 4)
    ;
  std::printf("%d %d %g %g %d %d\n", p.a, p.b, grid[0][0], grid[1][1], i,
              alias);
}
