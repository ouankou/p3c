#include <stdio.h>

// Iterations that wait for earlier ones
#define N 40
#define M 30

static int chain(int n, int chunk) {
  int a[N] = {1};
#pragma omp parallel for ordered(1) num_threads(4) schedule(static, chunk)
  for (int i = 1; i < n; i++) {
    int own = i * 7;
#pragma omp ordered depend(sink : i - 1)
    a[i] = (a[i - 1] * 3 + own) % 1000;
#pragma omp ordered depend(source)
  }
  return a[n > 0 ? n - 1 : 0];
}

static int wavefront(void) {
  static int b[N][M];
  int sum = 0, last = 0;
#pragma omp parallel num_threads(4)
  {
#pragma omp for ordered(2) schedule(dynamic) reduction(+ : sum) nowait
    for (int i = 1; i < N; i += 2)
      for (int j = M - 1; j >= 1; j--) {
#pragma omp ordered depend(sink : i - 2, j) depend(sink : i, j + 1)
        b[i][j] =
            ((i > 2 ? b[i - 2][j] : 1) + (j + 1 < M ? b[i][j + 1] : 2)) % 997;
        sum += b[i][j];
#pragma omp ordered depend(source)
      }
#pragma omp for ordered(1) lastprivate(last)
    for (unsigned k = 0; k < 20; k += 5u) {
#pragma omp ordered depend(sink : k - 5)
      last = k;
#pragma omp ordered depend(source)
    }
  }
  return sum * 100 + last;
}

static int collapsed(void) {
  static int c[6][7][8];
  int i, j, k;
#pragma omp parallel for collapse(2) ordered(3) num_threads(3) private(j, k)
  for (i = 0; i < 6; i++)
    for (j = 0; j < 7; j++)
      for (k = 0; k < 8; k++) {
#pragma omp ordered depend(sink : i, j - 1, k) depend(sink : i - 1, j, k)
        c[i][j][k] =
            (j > 0 ? c[i][j - 1][k] : 1) + (i > 0 ? c[i - 1][j][k] : k);
#pragma omp ordered depend(source)
      }
  return c[5][6][0];
}

// The index can be on either side of the test, and a loop can end with `!=`.
static int other_headers(void) {
  int d[9][9][9] = {{{0}}};
#pragma omp parallel for ordered(3) num_threads(3) schedule(static, 1)
  for (int i = 1; 9 > i; i++)
    for (int j = 1; j != 9; ++j)
      for (int k = 8; 1 <= k; --k) {
#pragma omp ordered depend(sink : i - 1, j, k) depend(sink : i, j - 1, k + 1)
        d[i][j][k] =
            (d[i - 1][j][k] * 3 + (k < 8 ? d[i][j - 1][k + 1] : i) + j) % 991;
#pragma omp ordered depend(source)
      }
  return d[8][8][1];
}

// Without directives in it, the clause changes nothing.
static int without_dependences(void) {
  int sum = 0;
#pragma omp parallel for ordered(2) num_threads(2) reduction(+ : sum)
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 5; j++)
      sum += i * j;
  return sum;
}

int main(void) {
  printf("%d %d %d %d\n", chain(N, 1), chain(N, 3), chain(1, 1), chain(0, 1));
  printf("%d\n", wavefront());
  printf("%d\n", collapsed());
  printf("%d\n", other_headers());
  printf("%d\n", without_dependences());
  return 0;
}
