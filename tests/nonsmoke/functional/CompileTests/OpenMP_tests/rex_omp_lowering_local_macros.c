/* The names of macros mean something only in a part of the file. */
#include <stdio.h>

#define COUNT 10
#define SQUARE(x) ((x) * (x))
#define NAME "first"

static int first(void) {
  int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
  total += COUNT + SQUARE(COUNT) + NAME[0];
  return total;
}

#undef COUNT
#undef SQUARE
#undef NAME
#define COUNT 20
#define SQUARE(x) ((x) + 1)
#define NAME "second"

static int second(void) {
  int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
  total += COUNT + SQUARE(COUNT) + NAME[0];
  return total;
}

static int twice(int x) {
#define FACTOR 2
  return FACTOR * x;
#undef FACTOR
}

struct point {
  int value;
};

/* Macros that a function defines before a region */
static double before(void) {
  double total = 0;
  struct point p = {4};
#define TYPE short
#define CALL twice
#define FIELD value
#define STATEMENT total += 3;
#define WIDE 5000000000LL
#define REAL 0.5f
#define TEXT                                                                   \
  "ab"                                                                         \
  "cd"
#define NEGATIVE (-7)
#define VARIABLE total
#define NESTED (NEGATIVE + COUNT)
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
    TYPE narrow = (TYPE)p.FIELD + CALL(3);
    total += narrow + CALL(NEGATIVE) + NESTED;
    STATEMENT
    VARIABLE += WIDE + REAL + sizeof(TEXT);
  }
#undef CALL
  return total;
}

/* Macros that regions define for the rest of the function */
static int inside(void) {
  int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
#define A 1
    total += A;
  }
  total += A;
#pragma omp parallel for num_threads(2) reduction(+ : total)
  for (int i = 0; i < 4; ++i) {
#undef A
#define A 2
    total += A;
#define B 3
  }
  total += A * B;
#pragma omp parallel num_threads(2)
  {
#pragma omp for reduction(+ : total)
    for (int i = 0; i < 4; ++i) {
#define C 4
      total += C;
    }
#pragma omp single
    {
#define D (C + 1)
      total += D;
    }
#pragma omp critical
    {
#undef C
#define C 6
      total += C + D;
    }
#pragma omp barrier
#pragma omp sections reduction(+ : total)
    {
#pragma omp section
      {
#define E 7
        total += E;
      }
#pragma omp section
      total += E + D;
    }
#pragma omp master
#pragma omp task shared(total)
    {
#define F 8
      total += F;
    }
#undef B
  }
#ifndef B
  total += C + D + E + F;
#endif
  if (total > 0)
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
#define G 9
    total += G;
  }
  for (int i = 0; i < 2; ++i)
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
    total += G;
#undef G
  }
#ifdef G
  total = 0;
#endif
  do {
#pragma omp parallel num_threads(2) reduction(+ : total)
    {
#define H 10
      total += H;
    }
  } while (total < 0);
  {
    total += 1;
#pragma omp parallel num_threads(2) reduction(+ : total)
    {
#define I 11
      total += I;
    }
    /* The last lines of a block */
#define K 12
  }
#ifdef K
  total += H + I + K;
#endif
  return total;
}

/* A region can save and restore macros, and set the line. */
#define SIZE 10
static int saved(int n) {
  int x = 0;
#pragma push_macro("SIZE")
#pragma omp parallel num_threads(1)
  {
    x += SIZE;
#undef SIZE
#define SIZE 100
    x += SIZE;
  }
  x += SIZE;
#pragma pop_macro("SIZE")
  if (n > 1)
#pragma omp parallel num_threads(1)
  {
#pragma push_macro("SIZE")
#undef SIZE
#define SIZE 1000
    x += SIZE;
#pragma pop_macro("SIZE")
    x += SIZE;
#define FIRST_LINE 500
#line FIRST_LINE
    x += FIRST_LINE;
#undef FIRST_LINE
  }
  return x + SIZE;
}

static int after(void) { return SIZE; }

int main(void) {
  printf("%d %d\n", first(), second());
  printf("%.1f\n", before());
  printf("%d\n", inside());
  printf("%d %d\n", saved(2), after());
  return 0;
}
