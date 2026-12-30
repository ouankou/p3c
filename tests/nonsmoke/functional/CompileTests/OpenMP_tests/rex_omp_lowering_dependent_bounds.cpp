// The outlined functions of templates have parameters for arrays with bounds
// that name parameters of the template.  The target region makes the lowering
// copy the whole program for the device.

#include <cstdio>

template <int N> struct Holder {
  int values[N];
};

template <int M, class T> int arrays(T sum) {
  T row[M] = {}, matrix[M][M + 1] = {};
  int fixed[2][M] = {{1}};
  row[M - 1] = 1;
  matrix[1][M] = 2;
#pragma omp parallel for num_threads(2) reduction(+ : sum)
  for (int i = 0; i < M; ++i)
    sum += row[i] + matrix[1][i + 1] + fixed[0][i];
#pragma omp parallel num_threads(1)
#pragma omp single
#pragma omp task shared(sum, row)
  sum += row[M - 1];
  return (int)sum;
}

template <int M> struct Table {
  int rows[M][M + 1];
  template <int K> int sum(int (&list)[K], int (*lists)[M + K]) {
    int result = 0;
    Holder<M> holders[K] = {{{3}}};
#pragma omp parallel num_threads(1) shared(result, list, holders)
    result = rows[M - 1][M] + list[K - 1] + lists[0][M + K - 1] +
             holders[0].values[0];
    return result;
  }
  int last();
};

template <int N> int Table<N>::last() {
  int list[N + 1] = {}, result = 0;
#pragma omp parallel num_threads(1) shared(result, list)
  {
    list[N] = rows[N - 1][N];
    result = list[N];
  }
  return result;
}

int target(int sum) {
  int list[3] = {1, 2, 3};
#pragma omp target map(tofrom : sum) map(to : list)
  for (int i = 0; i < 3; ++i)
    sum += list[i];
  return sum;
}

int main() {
  Table<2> table = {{{1, 2, 3}, {4, 5, 6}}};
  int list[1] = {7}, lists[1][3] = {{8, 9, 10}};
  std::printf("%d %d\n", arrays<2>(1), arrays<3>(2L));
  std::printf("%d %d\n", table.sum(list, lists), table.last());
  std::printf("%d\n", target(1));
}
