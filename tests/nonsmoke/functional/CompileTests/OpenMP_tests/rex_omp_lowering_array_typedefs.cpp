/* Each thread gets a copy of an array, also if the type of the array is a
   typedef. */
#include <cstdio>

typedef int row[3];
typedef row matrix[2];

int file_scope() {
  row values = {1, 2, 3};
  matrix rows = {{1, 2, 3}, {4, 5, 6}};
  const row constant = {7, 8, 9};
  int sum = 0;
#pragma omp parallel num_threads(4) firstprivate(values, rows, constant)       \
    reduction(+ : sum)
  {
    values[2]++;
    rows[1][0]++;
    sum += values[2] * 100 + rows[1][0] * 10 + constant[0];
  }
  return sum + values[2] + rows[1][0];
}

// This is the original array, not a copy: the type of `rows` is a pointer.
int parameter(matrix rows, int index) {
  int sum = 0;
#pragma omp parallel num_threads(2) firstprivate(rows, index) reduction(+ : sum)
  sum += rows[index][2];
  return sum;
}

namespace outer {
typedef double pair[2];
double types() {
  pair values = {0.5, 1};
  double sum = 0;
#pragma omp parallel for num_threads(2) firstprivate(values) reduction(+ : sum)
  for (int i = 0; i < 2; i++)
    sum += values[i];
  return sum;
}
} // namespace outer

struct user {
  int run() {
    typedef int pair[2];
    pair values = {3, 4};
    int sum = 0;
#pragma omp parallel num_threads(2) firstprivate(values) reduction(+ : sum)
    sum += values[1]++;
    return sum * 10 + values[1];
  }
};

int main() {
  matrix rows = {{1, 2, 3}, {4, 5, 6}};
  std::printf("%d\n", file_scope());
  std::printf("%d\n", parameter(rows, 1));
  std::printf("%g\n", outer::types());
  std::printf("%d\n", user().run());
  return 0;
}
