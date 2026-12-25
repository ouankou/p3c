// The thread that runs a single region gives the values of its copyprivate
// variables to the others.
#include <omp.h>
#include <stdio.h>

struct Pair {
  int first;
  double second;
};

static int seed;
#pragma omp threadprivate(seed)

static int orphan(int value) {
  int local = 0;
#pragma omp single copyprivate(local)
  local = value;
  return local;
}

int main(void) {
  int x = 1, values[3] = {0, 0, 0}, sum = 0;
  struct Pair pair = {0, 0};
  int *p = &x;
  double total = 0;
  omp_set_dynamic(0);
#pragma omp parallel num_threads(4) firstprivate(x, values, pair) private(p)   \
    shared(sum, total)
  {
    int local = orphan(5);
#pragma omp single copyprivate(x, values, pair, p, seed)
    {
      x = 9;
      for (int i = 0; i < 3; i++)
        values[i] = i + 1;
      pair.first = 6;
      pair.second = 0.5;
      p = &sum;
      seed = 40;
    }
#pragma omp critical
    {
      *p += x + values[0] + values[1] + values[2] + pair.first + seed + local;
      total += pair.second;
    }
  }
  printf("%d %g %d\n", sum, total, x);
  return 0;
}
