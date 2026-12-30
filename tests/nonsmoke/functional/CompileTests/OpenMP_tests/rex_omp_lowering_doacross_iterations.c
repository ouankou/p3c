#include <stdio.h>

// The clause that names the current iteration
static int one_loop(int n) {
  int x = 1;
  long i;
#pragma omp parallel for ordered(1) num_threads(3)
  for (i = n; i > 0; --i) {
#pragma omp ordered doacross(sink : i + 1)
    x = (x * 5 + (int)i) % 1013;
#pragma omp ordered doacross(source:)
  }
#pragma omp parallel for ordered(1) num_threads(3) schedule(guided)
  for (int i = 0; i < n; i++) {
#pragma omp ordered doacross(sink : omp_cur_iteration - 1)
    x = (x * 5 + i) % 1013;
#pragma omp ordered doacross(source : omp_cur_iteration)
  }
  return x;
}

// The iteration before the current one can belong to another iteration of the
// outer loop.  Clang's program waits for a wrong one.
static int two_loops(void) {
  int x = 1;
#pragma omp parallel for ordered(2) num_threads(4) schedule(dynamic)
  for (int i = 0; i < 8; i++)
    for (int j = 8; j >= 0; j -= 3) {
#pragma omp ordered doacross(sink : omp_cur_iteration - 1)
      x = (x * 7 + i + j) % 1009;
#pragma omp ordered doacross(source : omp_cur_iteration)
    }
  return x;
}

// An iteration that the loops don't have is ignored.  Clang's program waits
// forever for one behind the last iteration.
static int behind_the_end(void) {
  static int c[6][7][8];
#pragma omp parallel for collapse(2) ordered(3) num_threads(3)
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 7; j++)
      for (int k = 0; k < 16; k += 2) {
#pragma omp ordered depend(sink : i, j - 1, k + 2) depend(sink : i - 1, j, k)  \
    depend(sink : i, j, k - 1)
        c[i][j][k / 2] = (j > 0 && k < 14 ? c[i][j - 1][k / 2 + 1] : 1) +
                         (i > 0 ? c[i - 1][j][k / 2] : i);
#pragma omp ordered depend(source)
      }
  return c[5][6][0];
}

// The distance of the bounds can be larger than the largest signed number.
static int far_bounds(int down) {
  const long long far = 6000000000000000000LL, step = 4000000000000000000LL;
  int x = 1;
#pragma omp parallel num_threads(3)
  if (down) {
#pragma omp for ordered(1) schedule(static, 1)
    for (long long i = far; i > -far; i -= step) {
#pragma omp ordered doacross(sink : omp_cur_iteration - 1)
      x = x * 10 + (int)(i / 2000000000000000000LL);
#pragma omp ordered doacross(source : omp_cur_iteration)
    }
  } else {
#pragma omp for ordered(1) schedule(dynamic)
    for (long long i = -far; i < far; i += step) {
#pragma omp ordered doacross(sink : omp_cur_iteration - 1)
      x = x * 10 + (int)(i / 2000000000000000000LL);
#pragma omp ordered doacross(source : omp_cur_iteration)
    }
  }
  return x;
}

static void check(const char *name, int value, int expected) {
  if (value != expected)
    printf("%s: %d instead of %d\n", name, value, expected);
}

int main(void) {
  int one = 1, two = 1;
  for (int i = 50; i > 0; i--)
    one = (one * 5 + i) % 1013;
  for (int i = 0; i < 50; i++)
    one = (one * 5 + i) % 1013;
  for (int i = 0; i < 8; i++)
    for (int j = 8; j >= 0; j -= 3)
      two = (two * 7 + i + j) % 1009;
  check("one loop", one_loop(50), one);
  check("no iterations", one_loop(0), 1);
  check("one iteration", one_loop(1), 30);
  check("two loops", two_loops(), two);
  check("behind the end", behind_the_end(), 792);
  check("far bounds", far_bounds(0), 691);
  check("far bounds, down", far_bounds(1), 1309);
  return 0;
}
