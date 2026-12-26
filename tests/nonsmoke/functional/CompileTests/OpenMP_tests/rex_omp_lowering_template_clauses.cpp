// Clauses can name the parameters of a template.
#include <cstdio>
#include <omp.h>

template <typename T, int N> T clauses(T start) {
  T out = start;
  T first = start;
  T last = 0;
  int threads = 0;
#pragma omp parallel num_threads(N) if (N > 1) firstprivate(first)
  {
#pragma omp single
    threads = omp_get_num_threads();
#pragma omp for schedule(static, N) lastprivate(last)
    for (int i = 0; i < 20; i++)
      last = first + i;
  }
  return out + last + threads;
}
template <typename T> T constructs(T start) {
  T a = 0, b = 0, c = 0, copied = 0;
#pragma omp parallel sections
  {
#pragma omp section
    a = start;
#pragma omp section
    b = start + 1;
  }
#pragma omp parallel
  {
    T own;
#pragma omp single copyprivate(own)
    own = start * 2;
#pragma omp critical
    copied = own;
#pragma omp for collapse(2) reduction(+ : c)
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 4; j++)
        c += i * j;
#pragma omp barrier
#pragma omp master
    a += 1;
  }
  return a + b + c + copied;
}
static void constructs_and_clauses() {
  printf("%d %g\n", clauses<int, 3>(5), clauses<double, 2>(0.5));
  printf("%d %g\n", constructs(5), constructs(0.5));
}

// The parameter hides the variable. A definition outside of the class can give
// the parameters other names.
const int Count = 7;
template <int Count> int hides() {
  int n = 0;
#pragma omp parallel num_threads(Count)
#pragma omp atomic
  n++;
  return n;
}
template <typename T, int Threads> struct Team {
  static int size();
  template <int More> static int larger();
};
template <typename T, int Width> int Team<T, Width>::size() {
  int n = 0;
#pragma omp parallel num_threads(Width)
#pragma omp atomic
  n++;
  return n;
}
template <typename T, int Width>
template <int More>
int Team<T, Width>::larger() {
  int n = 0;
#pragma omp parallel num_threads(Width + More)
#pragma omp atomic
  n++;
  return n;
}

int main() {
  constructs_and_clauses();
  printf("%d %d %d %d\n", hides<2>(), Count, Team<int, 3>::size(),
         Team<int, 1>::larger<3>());
  return 0;
}
