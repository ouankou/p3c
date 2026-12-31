// Which mapper a kernel uses, and what it does with the map type of the clause
#include <stdio.h>

struct Vector {
  int size;
  int *data;
};

#pragma omp declare mapper(part : struct Vector v) map(to : v.size, v.data)    \
    map(tofrom : v.data[0 : 3])

static int errors = 0;

static void check(const char *what, int value, int expected) {
  if (value != expected) {
    printf("%s: expected %d, have %d\n", what, expected, value);
    ++errors;
  }
}

// The branches of an if statement don't see each other's declarations.
static void branches(int n) {
  int data[3] = {1, 2, 3};
  struct Vector v = {3, data};
  if (n == 0) {
#pragma omp declare mapper(part : struct Vector v) map(to : v.size, v.data)    \
    map(to : v.data[0 : 3])
#pragma omp target map(mapper(part), tofrom : v)
    v.data[0] += 10;
  } else if (n == 1) {
#pragma omp target map(mapper(part), tofrom : v)
    v.data[1] += 10;
  } else {
#pragma omp target map(mapper(part), tofrom : v)
    v.data[2] += 10;
  }
  check("first element", data[0], 1);
  check("second element", data[1], n == 1 ? 12 : 2);
  check("third element", data[2], n == 2 ? 13 : 3);
}

struct Buffers {
  int input, output, scratch, both;
};

#pragma omp declare mapper(struct Buffers b) map(to : b.input)                 \
    map(from : b.output) map(alloc : b.scratch) map(tofrom : b.both)

// Members are copied only if both the clause and the mapper say so.
static void copies(void) {
  struct Buffers b = {1, 2, 3, 4};
#pragma omp target map(tofrom : b)
  {
    b.scratch = b.input + b.both;
    b.output = b.scratch * 10;
    b.both = b.scratch * 100;
    b.input = 7;
    b.scratch = 8;
  }
  check("input of tofrom", b.input, 1);
  check("output of tofrom", b.output, 50);
  check("scratch of tofrom", b.scratch, 3);
  check("both of tofrom", b.both, 500);

#pragma omp target map(from : b)
  {
    b.input = 20;
    b.output = 21;
    b.scratch = 22;
    b.both = 23;
  }
  check("input of from", b.input, 1);
  check("output of from", b.output, 21);
  check("scratch of from", b.scratch, 3);
  check("both of from", b.both, 23);

  int sum = 0;
#pragma omp target map(to : b) map(from : sum)
  {
    sum = b.input + b.both;
    b.input = 30;
    b.output = 31;
    b.scratch = 32;
    b.both = 33;
  }
  check("sum of to", sum, 24);
  check("input of to", b.input, 1);
  check("output of to", b.output, 21);
  check("scratch of to", b.scratch, 3);
  check("both of to", b.both, 23);

#pragma omp target map(alloc : b)
  {
    b.input = 40;
    b.output = 41;
    b.scratch = 42;
    b.both = 43;
  }
  check("input of alloc", b.input, 1);
  check("output of alloc", b.output, 21);
  check("scratch of alloc", b.scratch, 3);
  check("both of alloc", b.both, 23);
}

static void data_regions(void) {
  struct Buffers b = {1, 2, 3, 4};
#pragma omp target enter data map(to : b)
#pragma omp target map(alloc : b)
  {
    b.output = b.input + b.both;
    b.both = 6;
    b.input = 7;
    b.scratch = 8;
  }
#pragma omp target exit data map(from : b)
  check("input of a region", b.input, 1);
  check("output of a region", b.output, 5);
  check("scratch of a region", b.scratch, 3);
  check("both of a region", b.both, 6);
}

int main(void) {
  for (int n = 0; n < 3; ++n)
    branches(n);
  copies();
  data_regions();
  return errors != 0;
}
