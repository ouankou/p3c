#include <omp.h>
#include <stdio.h>

extern int declared_first;
#pragma omp threadprivate(declared_first)
int declared_first = 3;
static int own_first = 1, shared_second = 2;
#pragma omp threadprivate(own_first)
int declared_later[2];
#pragma omp threadprivate(declared_later)
extern int declared_later[2];

static int global(void) {
  int sum = 0;
#pragma omp parallel num_threads(3) reduction(+ : sum)
  {
    declared_first += 1;
    own_first += 1;
    declared_later[1] += 2;
#pragma omp atomic
    shared_second += 1;
    sum += declared_first + own_first + declared_later[1];
  }
  return sum * 10 + shared_second;
}

enum { SIZE = 3 };

// Static variables of a function, with types of the function
static int local(int step) {
  enum { FIRST = 2, COUNT = 4 };
  typedef struct {
    int part[COUNT];
  } parts;
  static parts all = {{FIRST, 1}};
  static struct pair {
    int x, y;
  } one = {1, 2}, other = {3, 4};
  static int plain = 1, own = COUNT, *pointer;
  static int more[SIZE][COUNT] = {{1, 2}, {3}};
#pragma omp threadprivate(all, one)
#pragma omp threadprivate(own, pointer, more)
  int sum = 0;
#pragma omp parallel num_threads(3) copyin(own, all, one, more)                \
    reduction(+ : sum)
  {
    own += step;
    all.part[1] += step;
    one.x += omp_get_thread_num();
    pointer = &own;
    *pointer += 1;
    more[1][0] += one.y;
#pragma omp atomic
    plain += 1;
    sum += own + all.part[0] + all.part[1] + one.x + more[1][0] + other.y;
#pragma omp task shared(sum)
    {
      static int inner = 5;
#pragma omp threadprivate(inner)
#pragma omp parallel num_threads(1)
      inner = 5;
      sum += inner;
    }
#pragma omp taskwait
  }
  return sum * 100 + plain + own + *pointer;
}

// Two variables with the name of one in another function
static int again(void) {
  static int own = 100;
#pragma omp threadprivate(own)
  int sum = 0;
#pragma omp parallel for num_threads(2) reduction(+ : sum)
  for (int i = 0; i < 8; i++)
    sum += own;
  for (int i = 0; i < 2; i++) {
    static _Thread_local int own = 1;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += own;
  }
  return sum;
}

// A block can declare a variable that is defined elsewhere.
static int elsewhere(void) {
  extern _Thread_local int defined_later;
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += defined_later;
  return sum;
}

static int elsewhere_again(void) {
  extern _Thread_local int defined_later, global_later;
  extern int shared_later;
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
    extern _Thread_local int defined_later;
    sum += defined_later * global_later + shared_later;
  }
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += defined_later;
  return sum;
}

int main(void) {
  extern _Thread_local int defined_later;
  defined_later = 5;
  printf("%d\n", global());
  printf("%d\n", local(1));
  printf("%d\n", local(2));
  printf("%d\n", again());
  printf("%d %d\n", elsewhere(), elsewhere_again());
  return 0;
}

_Thread_local int defined_later = 3, global_later = 2;
int shared_later = 1;
