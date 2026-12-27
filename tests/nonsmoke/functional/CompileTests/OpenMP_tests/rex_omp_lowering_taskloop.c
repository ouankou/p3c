/* Tasks that run parts of a loop */
#include <limits.h>
#include <omp.h>
#include <stdio.h>

static void nested(int *cells, int n) {
#pragma omp taskloop
  for (int i = 0; i < n; i++) {
    int first = i;
#pragma omp taskloop grainsize(1) firstprivate(first)
    for (int j = 0; j < 4; j++)
#pragma omp task
      cells[i * 4 + j] = first + j;
  }
}

static int digest(const int *cells, int n) {
  int result = 0;
  for (int i = 0; i < n; i++)
    result = (result * 3 + cells[i]) % 10007;
  return result;
}

static void sizes(void) {
  int cells[20] = {0};
#pragma omp parallel num_threads(3)
#pragma omp single
  {
#pragma omp taskloop grainsize(4)
    for (int i = 0; i < 20; i++)
      cells[i] = i;
#pragma omp taskloop num_tasks(3) nogroup
    for (long i = 19; i > 0; i -= 3)
      cells[i] += 100;
#pragma omp taskwait
#pragma omp taskloop grainsize(strict : 6)
    for (unsigned i = 0; i < 20u; i++)
      cells[i] += 1;
    /* A loop without iterations, and one whose last index is the largest */
#pragma omp taskloop
    for (int i = 5; i < 5; i++)
      cells[i] = 0;
#pragma omp taskloop num_tasks(100)
    for (int i = INT_MAX - 3; i < INT_MAX; i++)
      cells[INT_MAX - i] += 7;
  }
  printf("sizes %d\n", digest(cells, 20));
}

static void clauses(void) {
  int sum = 0, last = -1, i, n = 30, given = 5, largest = 0, seen[30];
#pragma omp parallel num_threads(4) shared(sum, last, seen, largest)
#pragma omp master
  {
#pragma omp taskloop reduction(+ : sum) lastprivate(last) firstprivate(given)  \
    shared(seen) private(i)
    for (i = 0; i < n; i++) {
      given++;
      sum += i;
      seen[i] = given > 5;
      last = i * 2;
    }
#pragma omp taskloop collapse(2) reduction(max : largest) if (taskloop : n > 40)
    for (int p = 0; p < 5; p++)
      for (int q = 0; q < 6; q++)
        largest = largest > p * q ? largest : p * q;
  }
  printf("clauses %d %d %d %d %d\n", sum, last, digest(seen, 30), given,
         largest);
}

static void indices(void) {
  int i, k, j = -1, sum = 0, n = 6, cells[6];
  double values[n];
  for (i = 0; i < n; i++)
    values[i] = i;
#pragma omp parallel num_threads(2) shared(cells, values, n, i, j, k, sum)
#pragma omp single
  {
#pragma omp taskloop lastprivate(j)
    for (int c = 0; c < 6; c++) {
      for (j = 0; j < 3; j++)
        cells[c] = j;
      j += c;
    }
#pragma omp taskloop untied mergeable priority(2) final(n > 3)
    for (int c = 0; c < n; c++)
      values[c] *= 2;
#pragma omp taskloop collapse(2) lastprivate(i, k) num_tasks(3)                \
    reduction(+ : sum)
    for (i = 0; i < 4; i++)
      for (k = 1; k < 6; k += 2)
        sum += i * k;
  }
  double total = 0;
  for (int c = 0; c < n; c++)
    total += values[c];
  printf("indices %d %d %d %d %d %g\n", j, digest(cells, 6), sum, i, k, total);
}

/* Unsigned bounds on both sides of the largest signed value */
static void unsigned_indices(void) {
  const unsigned long long middle = LLONG_MAX, end = ULLONG_MAX;
  unsigned long long sum = 0, last = 0;
#pragma omp parallel num_threads(3) shared(sum, last)
#pragma omp single
  {
#pragma omp taskloop num_tasks(3) reduction(+ : sum) lastprivate(last)
    for (unsigned long long i = middle - 1; i < middle + 3; ++i) {
      sum += i - middle + 2;
      last = i;
    }
#pragma omp taskloop grainsize(2) reduction(+ : sum)
    for (unsigned long long i = middle + 7; i > middle - 9; i -= 3)
      sum += (i - middle) * 100;
#pragma omp taskloop reduction(+ : sum)
    for (unsigned long long i = end - 4; i < end; ++i)
      sum += (end - i) * 10000;
    /* Without iterations */
#pragma omp taskloop reduction(+ : sum)
    for (unsigned long long i = middle + 3; i < middle; ++i)
      sum++;
    /* Strides that a signed type does not have */
#pragma omp taskloop reduction(+ : sum)
    for (unsigned long long i = 5; i < 100; i += middle + 2)
      sum += 10000000;
#pragma omp taskloop num_tasks(2) reduction(+ : sum)
    for (unsigned long long i = end; i > middle; i -= middle + 1)
      sum += 100000000;
  }
  printf("unsigned %llu %llu\n", sum, last - middle);
}

static int next(int *calls) { return ++*calls; }

/* The clauses are evaluated once for all tasks. */
static void conditions(void) {
  int calls = 0, enabled = 0, last = 2, ran = 0, *none = NULL;
#pragma omp parallel num_threads(2) shared(calls, enabled, last, ran)
#pragma omp single
  {
#pragma omp taskloop num_tasks(3) if (next(&calls) < 0) priority(next(&calls))
    for (int i = 0; i < 6; i++)
      ran++;
#pragma omp taskloop num_tasks(5) if (enabled) shared(enabled)
    for (int i = 0; i < 5; i++)
      enabled = ran = ran * 2 + omp_in_final();
#pragma omp taskloop num_tasks(4) if (none) final(last == 2) shared(last)
    for (int i = 0; i < 4; i++) {
      last++;
      ran = ran * 2 + omp_in_final();
    }
  }
  printf("conditions %d %d %d\n", calls, last, ran);
}

static void combined(void) {
  int sum = 0, last = 0, cells[50] = {0};
#pragma omp parallel master taskloop reduction(+ : sum) num_threads(3)         \
    shared(cells)
  for (int i = 0; i < 50; i += 3) {
    sum += i;
    cells[i] = i;
  }
#pragma omp parallel master taskloop simd simdlen(4) if (parallel : sum > 0)   \
    lastprivate(last) shared(cells)
  for (int i = 0; i < 50; i++) {
    cells[i] += i;
    last = i;
  }
#pragma omp parallel num_threads(2)
  {
#pragma omp master taskloop simd num_tasks(5)
    for (int i = 0; i < 50; i++)
      cells[i] += 1;
#pragma omp barrier
#pragma omp masked taskloop
    for (int i = 0; i < 50; i++)
      cells[i] += 1;
#pragma omp barrier
#pragma omp single
#pragma omp taskloop simd
    for (unsigned i = 0; i < 50; i++)
      cells[i] += 1;
  }
  printf("combined %d %d %d\n", sum, last, digest(cells, 50));
}

int main(void) {
  int cells[40];
  sizes();
  clauses();
  indices();
  unsigned_indices();
  conditions();
  combined();
#pragma omp parallel num_threads(4)
#pragma omp single
  nested(cells, 10);
  printf("nested %d\n", digest(cells, 40));
  nested(cells, 5);
  printf("alone %d\n", digest(cells, 20));
  return 0;
}
