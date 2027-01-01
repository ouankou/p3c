// Objects of classes in kernels: assignment, arrays of objects, references,
// and inherited members in map clauses.
#include <cstdio>

struct base {
  int b;
  double *q;
};
struct derived : base {
  int d;
  int *p;
};
struct point {
  double x, y;
};
struct labeled_point : point {
  int n;
};
struct cell {
  labeled_point corner[2];
  int hits;
};
union number {
  int i[4];
  double d;
};
template <typename T> struct buffer {
  T *data;
  int size;
};

void assignment() {
  int n = 10;
  point p[10], q[10], r[10];
  for (int i = 0; i < n; i++)
    p[i].x = p[i].y = i;
#pragma omp target teams distribute parallel for map(tofrom : p, q, r)
  for (int i = 0; i < n; i++) {
    point t = p[9 - i];
    q[i] = p[9 - i];
    r[i].x = t.x + 1;
    r[i].y = q[i].y;
  }
  std::printf("assignment %g %g %g\n", q[3].x, q[9].x, r[2].x + r[2].y);
}

void arrays_of_objects() {
  int n = 40;
  labeled_point grid[5][8];
  cell cells[40];
  double sum[40], total = 0;
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 8; j++) {
      grid[i][j].x = i;
      grid[i][j].y = j * 0.5;
      grid[i][j].n = i * j;
    }
  for (int i = 0; i < n; i++)
    cells[i].hits = i;
#pragma omp target teams distribute parallel for map(to : grid)                \
    map(tofrom : cells) map(from : sum)
  for (int i = 0; i < n; i++) {
    labeled_point *row = grid[i % 5];
    labeled_point(*all)[8] = grid;
    double s = 0;
    for (int j = 0; j < 8; j++)
      s += row[j].x * all[i % 5][j].y + grid[i % 5][j].n;
    sum[i] = s;
    cells[i].corner[i % 2] = grid[i % 5][i % 8];
    cells[i].corner[1 - i % 2].x = s;
    cells[i].hits += cells[i].corner[i % 2].n;
  }
  for (int i = 0; i < n; i++)
    total += sum[i] * (i + 1) + cells[i].hits * 3 +
             cells[i].corner[i % 2].y + cells[i].corner[1 - i % 2].x;
  std::printf("arrays %g\n", total);
}

void add(int *a, const int &n, int &k) {
#pragma omp target teams distribute parallel for map(tofrom : a[0 : n])
  for (int i = 0; i < n; i++)
    a[i] += k;
}

struct table {
  int n = 20;
  int values[20];
  void fill() {
    int *p = values, count = n;
#pragma omp target teams distribute parallel for map(from : p[0 : count])
    for (int i = 0; i < count; i++)
      p[i] = i;
  }
};

void functions() {
  int k = 4;
  unsigned s = 0;
  table t;
  t.fill();
  add(t.values, 20, k);
  for (int i = 0; i < 20; i++)
    s = s * 3 + t.values[i];
  std::printf("functions %u\n", s);
}

void members() {
  double q[4] = {1, 2, 3, 4};
  int p[4] = {5, 6, 7, 8};
  derived v;
  v.b = 1;
  v.q = q;
  v.d = 2;
  v.p = p;
  derived &r = v;
  derived *o = &v;
#pragma omp target map(tofrom : v.q[0 : 4], v.b)
  {
    v.q[1] += v.b;
    v.b = 9;
  }
#pragma omp target map(tofrom : r.p[0 : 4], r.d) map(to : r.b)
  {
    r.p[0] += r.d;
    r.d = r.b;
  }
  std::printf("members %g %d %d %d\n", q[1], v.b, p[0], v.d);
#pragma omp target map(tofrom : o->p[1 : 2], o->q[0 : 1], o->d)
  {
    o->p[1] = 0;
    o->q[0] = o->p[2];
    o->d++;
  }
  std::printf("members %d %g %d\n", p[1], q[0], v.d);
  number w = {{1, 2, 3, 4}};
#pragma omp target map(tofrom : w)
  w.i[2] = 8;
  buffer<double> s = {q, 4};
  buffer<int> t = {p, 4};
#pragma omp target teams distribute parallel for map(tofrom : s.data[0 : 4])
  for (int i = 0; i < s.size; i++)
    s.data[i] *= 2;
#pragma omp target map(tofrom : t.data[0 : 4])
  t.data[3] = t.size;
  std::printf("members %d %g %g %d\n", w.i[2], q[0], q[3], p[3]);
}

int main() {
  assignment();
  arrays_of_objects();
  functions();
  members();
  return 0;
}
