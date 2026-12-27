// Parameters that are written as an array or a function are pointers.  Their
// type can come from a typedef, which can belong to a class template whose
// parameters have other names in the function.
#include <cstdio>

typedef int row[3];
typedef int function(int);

static int twice(int value) { return 2 * value; }

static int run(int matrix[2][3], row first, const row second, int written(int),
               function named, int (&reference)[3], int *pointer) {
  int result = 0;
#pragma omp parallel num_threads(2)                                            \
    shared(result, matrix, first, second, written, named, reference)
#pragma omp single
#pragma omp task shared(result) firstprivate(matrix, first, second, written,   \
                                                 named, reference, pointer)
  result = matrix[1][2] + first[1] + second[2] + written(3) + named(4) +
           reference[1] + *pointer;
  return result;
}

template <class T, int N> struct Holder {
  typedef T list[N];
  typedef T grid[N][N];
  T sum(list first, const list second, T third[N][2]);
  T sum(grid first, const grid second);
};
template <class A, int B>
A Holder<A, B>::sum(list first, const list second, A third[B][2]) {
  A result = 0;
#pragma omp parallel num_threads(2) shared(result, first, second, third)
#pragma omp single
#pragma omp task shared(result) firstprivate(first, second, third)
  result = first[0] + second[1] + third[1][1];
  return result;
}
template <class A, int B>
A Holder<A, B>::sum(grid first, const grid second) {
  A result = 0;
#pragma omp parallel num_threads(2) shared(result, first, second)
#pragma omp single
#pragma omp task shared(result) firstprivate(first, second)
  result = first[0][1] + second[1][1];
  return result;
}

int main() {
  int matrix[2][3] = {{1, 2, 3}, {4, 5, 6}}, list[] = {1, 2, 3};
  int grid[2][2] = {{1, 2}, {3, 4}};
  Holder<int, 2> holder;
  std::printf("%d %d %d\n",
              run(matrix, list, list, twice, twice, list, list),
              holder.sum(list, list, grid), holder.sum(grid, grid));
}
