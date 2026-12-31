#include <cstdio>

// Loops over the elements of arrays, whose indices are pointers
template <class T> struct Range {
  T *data;
  int n;
  T sum() const {
    T result = 0;
#pragma omp parallel for reduction(+ : result) schedule(static, 3)
    for (const T *p = data; p < data + n; ++p) {
      if (p == data + 1)
        continue;
      T p2 = *p;
      {
        T p = p2;
        result += p;
      }
    }
    return result;
  }
  T last() {
    T *p = nullptr;
#pragma omp parallel for lastprivate(p) schedule(monotonic : dynamic, 2)
    for (p = data; p < data + n; p += 3) {
      if (*p == 3)
        continue;
      *p += 1;
    }
    return p - data;
  }
};
struct Matrix {
  int rows[6][5];
  int total;
  void run();
};
void Matrix::run() {
  int sum = 0;
#pragma omp parallel for default(none) reduction(+ : sum) num_threads(3)
  for (int (*row)[5] = rows; row != rows + 6; ++row)
    for (int k = 0; k < 5; k++) {
      (*row)[k] = k;
      sum += (*row)[k];
    }
  total = sum;
#pragma omp parallel for default(none) reduction(+ : sum) num_threads(3)       \
    collapse(2)
  for (int (*row)[5] = rows; row != rows + 6; ++row)
    for (int *q = rows[0]; q < rows[0] + 5; q++)
      sum += *q * (row - rows);
  std::printf("%d %d\n", total, sum);
}
static int one(int x) { return x + 1; }
static int two(int x) { return x * 2; }
typedef double *Pointer;
int main() {
  double v[31];
  for (int i = 0; i < 31; i++)
    v[i] = i;
  Range<double> r{v, 31};
  std::printf("%.1f ", r.sum());
  std::printf("%.1f ", r.last());
  std::printf("%.1f\n", r.sum());
  Matrix m;
  m.run();
  int (*table[])(int) = {one, two, one, two};
  int calls = 0;
#pragma omp parallel for reduction(+ : calls)
  for (int (**f)(int) = table; f < table + 4; f++)
    calls += (*f)(10);
  Pointer p, q;
  int count = 0;
#pragma omp parallel for collapse(2) lastprivate(p, q) reduction(+ : count)
  for (p = v; p <= v + 9; p += 2)
    for (q = &v[30]; q > &v[4]; q -= 4)
      count++;
  std::printf("%d %d %d %d\n", calls, count, int(p - v), int(q - v));
  long seen = 0;
#pragma omp teams distribute parallel for num_teams(2)                         \
    reduction(+ : seen) default(none) shared(v)
  for (double *x = v; x < v + 31; x++)
    seen += (x - v);
#pragma omp parallel
#pragma omp single
#pragma omp taskloop grainsize(4) shared(seen) private(q)
  for (q = v; q < v + 31; q++) {
#pragma omp task shared(seen)
#pragma omp atomic
    seen += (q - v) * 2;
  }
  std::printf("%ld\n", seen);
  double s = 0;
#pragma omp simd reduction(+ : s)
  for (p = v; p < v + 31; ++p)
    s += *p;
  std::printf("%.1f %d\n", s, int(p - v));
  int i;
#pragma omp simd reduction(+ : s) collapse(2)
  for (p = v; p < v + 31; ++p)
    for (i = 9; i >= 0; i -= 3)
      s += *p * i;
  std::printf("%.1f %d %d\n", s, int(p - v), i);
#pragma omp simd reduction(+ : s)
  for (i = 1; i < 30; i += 4)
    s += v[i];
  std::printf("%.1f %d\n", s, i);
  auto f = [&](double *from, double *to) {
    double t = 0;
#pragma omp parallel for reduction(+ : t)
    for (auto it = from; it < to; ++it)
      t += *it;
    return t;
  };
  std::printf("%.1f\n", f(v, v + 20));
}
