/* A parameter that refers to an array is no pointer: regions get copies of the
   array.  A parameter that is declared as an array is one. */
#include <cstdio>

typedef int row[2];

int first(int (&view)[2]) {
  int result = 0;
#pragma omp parallel num_threads(2) firstprivate(view) shared(result)
#pragma omp critical
  {
    result = view[1];
    view[0] = 50;
  }
  return result * 100 + view[0];
}

int uninitialized(row &view) {
  int result = 0;
#pragma omp parallel num_threads(2) private(view) shared(result)
#pragma omp critical
  {
    view[0] = 50;
    view[1] = 5;
    result = view[1];
  }
  return result * 100 + view[0];
}

int last(int (&view)[3]) {
  int result = 0;
#pragma omp parallel for num_threads(2) lastprivate(view) reduction(+ : result)
  for (int i = 0; i < 3; i++) {
    view[0] = view[1] = i;
    view[2] = 7;
    result += view[1];
  }
  return result * 100 + view[0] * 10 + view[2];
}

int reduced(int (&view)[2], int more) {
#pragma omp parallel for num_threads(2) reduction(+ : view)
  for (int i = 0; i < 4; i++) {
    view[0] += 1;
    view[1] += more;
  }
  return view[1] * 100 + view[0];
}

int pointers(row &view, row both[2], const row (&all)[2]) {
  int result = 0;
#pragma omp parallel num_threads(2) firstprivate(view, both, all) shared(result)
#pragma omp critical
  {
    both++;
    result = view[1] + both[0][1] * 10 + all[1][0] * 100;
    view[0] = 50;
  }
  return result * 100 + view[0];
}

template <typename T, int N> T instance(T (&view)[N]) {
  T result = 0;
#pragma omp parallel num_threads(2)
#pragma omp for firstprivate(view) reduction(+ : result)
  for (int i = 0; i < N; i++) {
    result += view[i];
    view[i] = 50;
  }
  return result * 100 + view[0];
}

int main() {
  int pair[2] = {1, 2}, three[3] = {1, 2, 3}, both[2][2] = {{1, 2}, {3, 4}};
  std::printf("%d\n", first(pair));
  std::printf("%d\n", uninitialized(pair));
  std::printf("%d\n", last(three));
  std::printf("%d\n", reduced(pair, 3));
  std::printf("%d\n", pointers(pair, both, both));
  std::printf("%d\n", instance(both[0]));
  return 0;
}
