// Temporaries of classes and arrays in the statements of regions
#include <cstdio>

struct Point {
  int x, y;
};

static int use(const Point &p) { return p.x * 10 + p.y; }

int main() {
  Point p[4] = {};
  int r = 0, n = 3;
#pragma omp parallel for num_threads(2) reduction(+ : r)
  for (int i = 0; i < 4; i++)
    p[i] = Point{i, n}, r += use({i, n}) + use((Point){n, i});
#pragma omp parallel num_threads(1)
  if (r > 0)
    p[3] = (Point){n, 7};
  else
    p[2] = (Point){n, 7};
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(r)
  r += ((Point){1, n}).y + Point{2, 5}.y;
#pragma omp parallel num_threads(2) reduction(+ : r)
  {
    Point q = (Point){n, 1};
    r += use(q) + (Point){n, 2}.x;
  }
  std::printf("%d %d %d\n", r, use(p[2]), use(p[3]));
}
