// A task copies the values of its firstprivate variables when it is created,
// also when the region around it reaches them through a pointer.
#include <omp.h>
#include <stdio.h>

struct Pair {
  int first;
  double second[2];
};

static void explicit_clauses(void) {
  int x = 3, sum = 0, values[3] = {1, 2, 3}, shared_one = 5;
  struct Pair pair = {4, {1.5, 2.5}};
  int *p = values;
  double total = 0;
#pragma omp parallel num_threads(2)
  {
#pragma omp single
    {
      for (int i = 0; i < 4; i++) {
#pragma omp task firstprivate(x, values, pair, p) shared(sum, total) if (x > 2)
        {
          x += i;
          values[1] += x;
          pair.first += values[1];
          p++;
#pragma omp critical
          {
            sum += x + values[1] + pair.first + *p + shared_one;
            total += pair.second[1];
          }
        }
      }
#pragma omp taskwait
      sum += x + values[1] + pair.first + *p;
    }
  }
  printf("%d %d %d %d %d %g\n", sum, x, values[1], pair.first, *p, total);
}

// Without a clause, a variable of the region is firstprivate in the task.
static void implicit_variables(void) {
  int sum = 0, y = 9;
#pragma omp parallel num_threads(2) shared(sum, y)
  {
#pragma omp single
    {
      int k = 7;
#pragma omp task private(y) shared(sum)
      {
        y = k;
#pragma omp task firstprivate(y) shared(sum)
        {
          y += k;
#pragma omp atomic
          sum += y;
        }
#pragma omp taskwait
#pragma omp atomic
        sum += y;
      }
#pragma omp taskwait
      k = 1;
#pragma omp task
      {
        k += 2;
#pragma omp atomic
        sum += k;
      }
#pragma omp taskwait
      sum += 1000 * k;
    }
  }
  printf("%d %d\n", sum, y);
}

static void private_copies(void) {
  int x = 3, sum = 0;
#pragma omp parallel num_threads(2) shared(x, sum)
  {
#pragma omp single firstprivate(x)
    {
      x += 1;
#pragma omp task firstprivate(x) shared(sum)
      {
        x *= 2;
        sum += x;
      }
#pragma omp taskwait
      sum += 100 * x;
    }
  }
  printf("%d %d\n", sum, x);
}

int main(void) {
  omp_set_dynamic(0);
  explicit_clauses();
  implicit_variables();
  private_copies();
  return 0;
}
