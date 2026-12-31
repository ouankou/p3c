// A directive takes the statement behind it out of the text of its block.  Each
// function ends with such a statement in another place.
// clang-format off
#include <stdio.h>

#define ADD_FIVE(x) x += 5

static int total;

static void inLoop(int *values, int count) { // head
  /* before */
#pragma omp parallel for
  /* between */
  for (int i = 0; i < count; ++i) { // loop
    values[i] = i; /* inside */
    // last inside
  } // behind
  // end of the function
}

static void fromMacro(void) {
#pragma omp parallel num_threads(1)
  ADD_FIVE(total);
}

static void inBranches(int count) {
  switch (count) {
  case 1:
#pragma omp critical
    total += 7;
  default:
#pragma omp critical
    {
      total += 9;
    }
  }
  if (count)
#pragma omp critical
    total += 11;
  else
#pragma omp critical
    total += 13;
  while (count-- > 0)
#pragma omp critical
    total += 1;
}

static void severalDirectives(void) {
#pragma omp parallel num_threads(1)
#pragma omp single
#pragma omp task
  total += 17;
}

static void nested(void) {
#pragma omp parallel num_threads(1)
  {
#pragma omp for
    for (int i = 0; i < 3; ++i)
#pragma omp critical
      total += i;
  }
#pragma omp barrier
}

static void onOneLine(void) {
#pragma omp parallel num_threads(1)
  { total += 1; } }

static void withConditionals(void) {
#pragma omp parallel num_threads(1)
#if 1
  total += 2;
#else
  total += 3;
#endif
}

int main(void) {
  int values[4];
  inLoop(values, 4);
  fromMacro();
  inBranches(1);
  inBranches(0);
  severalDirectives();
  nested();
  onOneLine();
  withConditionals();
  {
    total += 1;
#pragma omp critical
    total += 1;
  }
  printf("%d %d\n", values[3], total);
  return 0;
}
