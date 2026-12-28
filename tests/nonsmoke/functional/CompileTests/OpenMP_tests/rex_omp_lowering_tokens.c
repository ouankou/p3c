/* The lowering together with the unparser's token mode, which copies the
 * unchanged parts of a function from the source. A copied directive would run
 * its region a second time.
 */
#include <omp.h>
#include <stdio.h>

#define ADD(variable, value) variable += value
#define BODY(variable)                                                         \
  {                                                                            \
    _Pragma("omp atomic") variable += 1;                                       \
  }

static int counter = 5;
#pragma omp threadprivate(counter)

int after_threadprivate = 1; // This comment stays.

static void increment(int *x) {
#pragma omp atomic
  *x += 1;
}

static void last_in_function(int *x) {
  *x = 1;
#pragma omp parallel num_threads(2)
  {
    increment(x);
  }
}

static void last_without_block(int *x) {
  *x   +=   1; /* unusual spaces */
#pragma omp parallel num_threads(2)
  increment(x);
}

static void last_in_nested_block(int *x) {
  if (*x > 0) {
    // A comment ahead of the directive.
#pragma omp parallel num_threads(2)
    increment(x);
  }
}

static int in_switch(int kind) {
  int r = 0;
  switch (kind) {
  case 0:
#pragma omp parallel num_threads(2) reduction(+ : r)
    r += 1;
    break;
  case 1:
    r = 10;
#pragma omp parallel num_threads(2) reduction(+ : r)
    ADD(r, 2);
  default:
    if (r > 0)
#pragma omp parallel num_threads(2) reduction(+ : r)
      r += 3;
  }
  return r;
}

static int loops(int n) {
  int r = 0;
#pragma omp parallel for num_threads(2) reduction(+ : r) schedule(static, 1)
  for (int i = 0; i < n;   i++)
    ADD(r, i);
#pragma omp parallel num_threads(2)
  {
#pragma omp for reduction(+ : r)
    for (int i = 0; i < n; i++)
      r += i;
#pragma omp barrier
#pragma omp single
    r += 100;
  }
  return r;
}

static int macros(void) {
  int r = 0;
#pragma omp parallel num_threads(2)
  BODY(r)
#pragma omp critical
  { ADD(r, 1); ADD(r, 2); }
  return r;
}

/* The types move out of the function. */
static int local_types(int n) {
  struct point { int x; int   y; };
  typedef struct point point_t;
  enum kind { small = 1, large = 7 } k = large;
  point_t p = {n, 2};
#pragma omp parallel num_threads(2) firstprivate(p, k)
  {
    p.x += k;
#pragma omp single
    p.y = p.x;
  }
  return p.x + p.y + small;
}

static int tasks(int n) {
  int a = 0, b = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
#pragma omp task shared(a) firstprivate(n)
    a = n;
#pragma omp task shared(b)
    {
      b = 2;
    }
#pragma omp taskwait
  }
  return a * 10 + b;
}

static int per_thread(void) {
  int sum = 0;
#pragma omp parallel num_threads(2) copyin(counter) reduction(+ : sum)
  {
    counter += omp_get_thread_num();
    sum += counter;
  }
  return sum;
}

int main(void) {
  int x = 0;
  last_in_function(&x);
  last_without_block(&x);
  last_in_nested_block(&x);
  printf("%d\n", x);
  printf("%d %d %d\n", in_switch(0), in_switch(1), in_switch(2));
  printf("%d %d %d\n", loops(10), macros(), local_types(3));
  printf("%d %d %d\n", tasks(4), per_thread(), after_threadprivate);
  return 0;
}
