#include <cstdio>

// Iterations that wait for earlier ones, in templates and member functions
template <class T> static T one_loop(int first, int last, int step) {
  T result = 1;
#pragma omp parallel for ordered(1) schedule(static, 1) num_threads(3)
  for (int i = first; i < last; i += step) {
#pragma omp ordered doacross(sink : omp_cur_iteration - 1)
    result = (result * 7 + (i - first) / step) % 101;
#pragma omp ordered doacross(source : omp_cur_iteration)
  }
  return result;
}

// The bounds are further apart than the largest signed number.
static int far_bounds(long long far, long long step) {
  int up = 1, down = 1;
#pragma omp parallel num_threads(3)
  {
#pragma omp for ordered(1) schedule(static, 1)
    for (long long i = -far; i < far; i += step) {
#pragma omp ordered doacross(sink : omp_cur_iteration - 1)
      up = up * 10 + static_cast<int>(i / (step / 2) + 5);
#pragma omp ordered doacross(source : omp_cur_iteration)
    }
#pragma omp for ordered(1) schedule(static)
    for (long long i = far; i > -far; i -= step) {
#pragma omp ordered doacross(sink : omp_cur_iteration - 1)
      down = down * 10 + static_cast<int>(i / (step / 2) + 5);
#pragma omp ordered doacross(source : omp_cur_iteration)
    }
  }
  return up * 10000 + down;
}

struct table {
  int rows, columns;
  int values[9][9];

  int fill() {
#pragma omp parallel for collapse(2) ordered(2) num_threads(4)                 \
    schedule(static, 1)
    for (int i = 1; i < rows; ++i)
      for (int j = 1; j < columns; ++j) {
#pragma omp ordered depend(sink : i - 1, j) depend(sink : i, j - 1)
        values[i][j] = (values[i - 1][j] + values[i][j - 1]) % 1009;
#pragma omp ordered depend(source)
      }
    return values[rows - 1][columns - 1];
  }
};

static void check(const char *name, long long value, long long expected) {
  if (value != expected)
    std::printf("%s: %lld instead of %lld\n", name, value, expected);
}

template <class T> static T serial(int iterations) {
  T result = 1;
  for (int i = 0; i < iterations; i++)
    result = (result * 7 + i) % 101;
  return result;
}

int main() {
  check("int", one_loop<int>(3, 60, 4), serial<int>(15));
  check("long long", one_loop<long long>(-20, 20, 1), serial<long long>(40));
  check("far bounds", far_bounds(6000000000000000000LL, 4000000000000000000LL),
        1246 * 10000 + 1864);
  table numbers = {9, 9, {}};
  for (int i = 0; i < 9; i++)
    numbers.values[i][0] = numbers.values[0][i] = 1;
  check("two loops", numbers.fill(), 12870 % 1009);
  return 0;
}
