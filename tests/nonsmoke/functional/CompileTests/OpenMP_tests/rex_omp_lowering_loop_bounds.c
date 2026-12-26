// The runtime computes with signed bounds. The lowered loops have to run the
// iterations of the source loops for every type of the index and the bounds,
// also if a loop has none.
#include <limits.h>
#include <stddef.h>
#include <stdio.h>

#define SHOW(name, first, last)                                                \
  printf("%s %ld %ld: %ld %ld\n", #name, (long)(first), (long)(last), count,   \
         sum)

static void size_index(size_t first, size_t last) {
  long count = 0, sum = 0;
#pragma omp parallel for reduction(+ : count, sum)
  for (size_t i = first; i < last; i++) {
    count++;
    sum += i;
  }
  SHOW(size_index, first, last);
}

static void size_index_down(size_t first, size_t last) {
  long count = 0, sum = 0;
#pragma omp parallel for schedule(static, 2) reduction(+ : count, sum)
  for (size_t i = first; i > last; i -= 3) {
    count++;
    sum += i;
  }
  SHOW(size_index_down, first, last);
}

static void unsigned_stride(unsigned long long first, int last) {
  long count = 0, sum = 0;
#pragma omp parallel for schedule(dynamic) reduction(+ : count, sum)
  for (unsigned long long i = first; i > last; i -= 2u) {
    count++;
    sum += i;
  }
  SHOW(unsigned_stride, first, last);
}

// The loop starts at a large value if `first` is negative.
static void signed_bound(int first, unsigned last) {
  long count = 0, sum = 0;
#pragma omp parallel for reduction(+ : count, sum)
  for (unsigned i = first; i < last; i += 3) {
    count++;
    sum += i % 7;
  }
  SHOW(signed_bound, first, last);
}

// The comparison converts the index.
static void signed_index(int first, size_t last) {
  long count = 0, sum = 0;
#pragma omp parallel for schedule(guided) reduction(+ : count, sum)
  for (int i = first; i <= last; i++) {
    count++;
    sum += i;
  }
  SHOW(signed_index, first, last);
}

static void character_index(unsigned char first, unsigned char last) {
  long count = 0, sum = 0;
#pragma omp parallel for reduction(+ : count, sum)
  for (unsigned char i = first; i < last; i += 2) {
    count++;
    sum += i;
  }
  SHOW(character_index, first, last);
}

static void constants(void) {
  long count = 0, sum = 0;
#pragma omp parallel for reduction(+ : count, sum)
  for (unsigned i = UINT_MAX - 4; i < UINT_MAX; i++) {
    count++;
    sum += i % 7;
  }
#pragma omp parallel for reduction(+ : count, sum)
  for (unsigned i = 7; i < 3u; i++) {
    count++;
    sum += i;
  }
  SHOW(constants, 0, 0);
}

// The index can be on either side of the test, which can also be `!=`.
static void tests(int last) {
  long count = 0, sum = 0;
#pragma omp parallel for reduction(+ : count, sum)
  for (int i = 0; last > i; i++) {
    count++;
    sum += i;
  }
#pragma omp parallel for reduction(+ : count, sum)
  for (int i = last; 0 <= i; i -= 2) {
    count++;
    sum += i;
  }
#pragma omp parallel for reduction(+ : count, sum)
  for (int i = 0; i != last; ++i) {
    count++;
    sum += i;
  }
#pragma omp parallel for schedule(dynamic, 2) reduction(+ : count, sum)
  for (int i = last; i != 0; i -= 1) {
    count++;
    sum += i;
  }
#pragma omp parallel for reduction(+ : count, sum)
  for (int i = last; 0 != i; i += -1) {
    count++;
    sum += i;
  }
  SHOW(tests, 0, last);
}

// Only the loops of a loop directive are canonical. The index of a loop in
// another region can wrap around.
static void serial(int last) {
  int count = 0, sum = 0;
#pragma omp parallel num_threads(1)
  {
#pragma omp single
    for (unsigned char i = 255; i != last; ++i) {
      count++;
      sum += i;
    }
  }
#pragma omp parallel for num_threads(1)
  for (int j = 0; j < 2; j++)
    for (unsigned char i = 254; i != last; ++i) {
      count++;
      sum += i;
    }
  SHOW(serial, 255, last);
}

int main(void) {
  size_index(0, 0);
  size_index(3, 3);
  size_index(9, 4);
  size_index(2, 21);
  size_index_down(0, 0);
  size_index_down(4, 9);
  size_index_down(20, 2);
  unsigned_stride(10, 0);
  unsigned_stride(3, 7);
  signed_bound(-10, UINT_MAX - 1);
  signed_bound(-10, 5);
  signed_bound(2, 30);
  signed_index(-5, 3);
  signed_index(0, 0);
  signed_index(1, 0);
  signed_index(4, 20);
  character_index(0, 0);
  character_index(200, 251);
  constants();
  tests(0);
  tests(9);
  serial(1);
  return 0;
}
