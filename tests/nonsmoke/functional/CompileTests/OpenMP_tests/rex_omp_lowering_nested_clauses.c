// A clause of a nested directive names the variable of the region around it,
// which can be a private copy or, in C, a pointer to a captured variable.
#include <omp.h>
#include <stdio.h>

static long reductions(void) {
  long total = 0;
#pragma omp parallel num_threads(4) reduction(+ : total)
  {
#pragma omp parallel num_threads(4) reduction(+ : total)
    for (int i = 0; i < 20000; i++)
      total += 1;
  }
  return total;
}

static int privates(void) {
  int x = 5, sum = 0;
#pragma omp parallel num_threads(2) private(x) shared(sum)
  {
    x = 7;
#pragma omp parallel num_threads(2) private(x) shared(sum)
    {
      x = 1;
#pragma omp atomic
      sum += x;
    }
#pragma omp parallel num_threads(2) firstprivate(x) shared(sum)
    {
      x += 1;
#pragma omp atomic
      sum += x;
    }
#pragma omp parallel num_threads(2) shared(sum, x)
    {
#pragma omp atomic
      sum += x;
    }
  }
  return sum * 10 + x;
}

static int expressions(void) {
  int threads = 1, on = 0, chunk = 1, count = 0;
#pragma omp parallel num_threads(2) firstprivate(threads, on, chunk)           \
    shared(count)
  {
    threads = 3;
    on = 1;
    chunk = 5;
#pragma omp parallel num_threads(threads) if (on) shared(count)
    {
#pragma omp atomic
      count += 1;
    }
#pragma omp for schedule(static, chunk)
    for (int i = 0; i < 20; i++) {
#pragma omp atomic
      count += 100 * chunk;
    }
  }
  return count;
}

static int captured_expressions(void) {
  int threads = 2, on = 1, chunk = 3, count = 0;
#pragma omp parallel num_threads(threads) if (on)                              \
    shared(threads, on, chunk, count)
  {
#pragma omp for schedule(dynamic, chunk + 1) reduction(+ : count)
    for (int i = 0; i < 17; i++)
      count += i;
#pragma omp parallel num_threads(threads + 1) if (on) shared(count)
    {
#pragma omp atomic
      count += 1000;
    }
  }
  return count;
}

static int arrays(void) {
  int values[3] = {1, 2, 3}, sum = 0;
#pragma omp parallel num_threads(2) shared(values, sum)
  {
#pragma omp for firstprivate(values) reduction(+ : sum)
    for (int i = 0; i < 6; i++)
      sum += values[i % 3];
#pragma omp parallel num_threads(2) firstprivate(values) shared(sum)
    {
      values[0] += 5;
#pragma omp atomic
      sum += values[0] * 100;
    }
  }
  return sum * 10 + values[0];
}

static int pointers(void) {
  int values[4] = {1, 2, 3, 4}, sum = 0;
  int *p = values;
#pragma omp parallel num_threads(2) shared(p, sum)
  {
#pragma omp single firstprivate(p)
    {
      p++;
      *p += 10;
      sum += p[1];
    }
#pragma omp parallel num_threads(2) firstprivate(p) reduction(+ : sum)
    {
      p += 2;
      sum += *p;
    }
  }
  return sum * 100 + *p * 50 + values[1];
}

static int worksharing(void) {
  int last = 1, sum = 0, mine = 2;
#pragma omp parallel num_threads(3) shared(last, sum, mine)
  {
#pragma omp for lastprivate(last) firstprivate(mine) reduction(+ : sum)
    for (int i = 0; i < 9; i++) {
      last = i;
      sum += mine;
    }
  }
#pragma omp parallel num_threads(2) firstprivate(last) reduction(+ : sum)
  {
#pragma omp parallel for num_threads(2) lastprivate(last) reduction(+ : sum)
    for (int i = 0; i < 6; i++) {
      last = i * 2;
      sum += 1;
    }
    sum += last;
  }
  return sum * 100 + last;
}

// The same variable, three regions deep.
static int depth(void) {
  int x = 1, sum = 0;
#pragma omp parallel num_threads(2) firstprivate(x) reduction(+ : sum)
  {
    x *= 2;
#pragma omp parallel num_threads(2) firstprivate(x) reduction(+ : sum)
    {
      x *= 3;
#pragma omp parallel num_threads(2) firstprivate(x) reduction(+ : sum)
      {
        x += 1;
        sum += x;
      }
      sum += x;
    }
    sum += x;
  }
  return sum * 10 + x;
}

int main(void) {
  omp_set_dynamic(0);
  omp_set_max_active_levels(3);
  printf("%ld %d %d\n", reductions(), privates(), expressions());
  printf("%d %d %d\n", captured_expressions(), arrays(), pointers());
  printf("%d %d\n", worksharing(), depth());
  return 0;
}
