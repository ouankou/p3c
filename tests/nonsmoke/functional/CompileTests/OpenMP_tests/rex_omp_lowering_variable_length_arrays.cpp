// Two array types with the same variable bound are different types in C++, so
// the function for a region can't repeat the type of an array.
#include <cstdio>

struct Counter {
  int value;
  Counter() : value(1) {}
};

struct Matrix {
  int size;
  const double *data;

  double trace(int scale) const {
    double r = 0;
    int weights[size];
#pragma omp parallel for num_threads(2)
    for (int i = 0; i < size; i++)
      weights[i] = scale;
#pragma omp parallel for num_threads(2) reduction(+ : r)
    for (int i = 0; i < size; i++)
      r += data[i * size + i] * weights[i];
    return r;
  }
};

template <class T> static T sum(int n, const T *data) {
  T copy[n];
  T r = 0;
  for (int i = 0; i < n; i++)
    copy[i] = data[i];
#pragma omp parallel for num_threads(2) reduction(+ : r)
  for (int i = 0; i < n; i++)
    r += copy[i];
#pragma omp parallel num_threads(2) firstprivate(copy) shared(r)
  {
    copy[0] = sizeof(copy);
#pragma omp critical
    r += copy[0];
  }
  return r;
}

int main() {
  int n = 3, m = 2, r = 0;
  int grid[n][m];
  Counter counters[n];
  int storage[] = {1, 2, 3, 4};
#pragma omp parallel num_threads(2)
  {
    int own[n];
#pragma omp for
    for (int i = 0; i < n; i++) {
      own[i] = sizeof(int[n]);
      for (int j = 0; j < m; j++)
        grid[i][j] = i + j + own[i];
      counters[i].value += i;
    }
#pragma omp single
    {
      auto rows = (int(*)[m])storage;
      rows[1][1] = 5;
    }
#pragma omp single
#pragma omp task
    for (int i = 0; i < n; i++)
      counters[i].value *= 2;
  }
  for (int i = 0; i < n; i++)
    r += grid[i][1] * counters[i].value;
  const double data[] = {1.5, 2, 3, 4};
  Matrix matrix = {2, data};
  std::printf("%d %d %g\n", r, storage[3], matrix.trace(3));
  std::printf("%d %g\n", sum(4, storage), sum(2, data));
}
