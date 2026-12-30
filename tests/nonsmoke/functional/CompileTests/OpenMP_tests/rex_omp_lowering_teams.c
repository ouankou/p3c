#include <omp.h>
#include <stdio.h>
#include <string.h>

// Teams of threads on the host
#define N 48

static int marks[N][N];
static int total;
static int counter;
#pragma omp threadprivate(counter)

static int missing(int n, int m) {
  int result = 0;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++)
      result += marks[i][j] != (i < n && j < m);
  memset(marks, 0, sizeof marks);
  return result;
}

static void loops(int first) {
  int last = 0, i, j, sum = 0;
#pragma omp teams distribute parallel for num_teams(3) thread_limit(4)         \
    firstprivate(first) lastprivate(last) collapse(2) private(sum)             \
    dist_schedule(static, 5) schedule(static, 2)
  for (i = 0; i < 40; i++)
    for (j = 0; j < 30; j++) {
#pragma omp atomic
      marks[i][j]++;
      last = first + i * j;
    }
  printf("%d %d\n", missing(40, 30), last);
#pragma omp teams distribute parallel for simd num_teams(2) safelen(4)         \
    aligned(marks : 4) reduction(+ : sum) if (parallel : first < 5)
  for (int k = 0; k < N; k++)
    sum += k + marks[k][0];
#pragma omp teams distribute simd num_teams(2) lastprivate(i) collapse(2)      \
    reduction(+ : sum)
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++)
      sum -= i + j;
  printf("%d %d\n", sum, i);
}

static void regions(int first) {
  int last = 0, sum = 0;
  double max = 0;
#pragma omp teams num_teams(4) default(none) shared(marks, last)               \
    firstprivate(first) reduction(max : max) reduction(+ : sum)
  {
    int own = 0;
#pragma omp distribute parallel for num_threads(2) reduction(+ : own)          \
    lastprivate(last)
    for (int k = N - 1; k >= 0; k -= 3) {
      own += k;
      last = k + first;
    }
    sum += own;
#pragma omp distribute dist_schedule(static, 1)
    for (unsigned k = 0; k < N; k++) {
#pragma omp parallel for num_threads(2)
      for (int l = 0; l < N; l++)
        marks[k][l]++;
    }
    first = omp_get_team_num();
#pragma omp parallel num_threads(2) reduction(max : max)
    max = first * 0.5 + omp_get_thread_num();
  }
  printf("%d %d %d %.1f\n", missing(N, N), last, sum, max);
}

// The construct that shares the loop is in another function.
static void add(const int *values, int n) {
  int own = 0;
#pragma omp distribute
  for (int i = 0; i < n; i++)
    own += values[i];
#pragma omp atomic
  total += own;
}

static int arrays(int n) {
  int values[n], part[3] = {1, 2, 3}, sums[4] = {0};
  for (int i = 0; i < n; i++)
    values[i] = i;
#pragma omp teams num_teams(3) firstprivate(n, part) reduction(+ : sums)
  {
    part[1] += omp_get_team_num();
    add(values, n);
#pragma omp distribute parallel for num_threads(2) firstprivate(part)          \
    reduction(+ : sums[ : 2])
    for (int i = 0; i < n; i++)
      sums[i % 2] += values[i] * part[0];
    sums[3] += part[1];
  }
  return sums[0] + 10 * sums[1] + 100 * sums[2] + 1000 * sums[3];
}

static void limits(void) {
  int level = -1, limit = 0, nested = 0;
#pragma omp teams num_teams(2) thread_limit(3) default(firstprivate)           \
    shared(level, limit, nested)
  {
    if (omp_get_team_num() == 1) {
      level = omp_get_level();
      limit = omp_get_thread_limit();
#pragma omp parallel num_threads(8)
#pragma omp single
      nested = omp_get_num_threads();
    }
  }
  printf("%d %d %d\n", level, limit, nested);
}

static void defaults(void) {
  int x = 5, k;
#pragma omp teams distribute parallel for default(firstprivate) lastprivate(x) \
    num_teams(2)
  for (int i = 0; i < N; i++)
    x = i;
#pragma omp teams distribute default(private) shared(total) num_teams(2)       \
    dist_schedule(static)
  for (k = 0; k < N; k++) {
    x = k;
#pragma omp atomic
    total += x;
  }
#pragma omp teams distribute parallel for num_teams(2) num_threads(2)
  for (k = 0; k < N; k++) {
    counter = k;
#pragma omp atomic
    total += counter;
  }
  printf("%d %d\n", x, total);
}

int main(void) {
  loops(7);
  regions(3);
  printf("%d\n", arrays(N));
  printf("%d\n", total);
  limits();
  defaults();
  return 0;
}
