// A directive takes the statement behind it out of the text of its block.
#include <stdio.h>

static int total;

static void fill(int *values, int count) {
#pragma acc parallel loop
  for (int i = 0; i < count; ++i)
    values[i] = i;
}

static void add(int *values) {
#pragma acc data copy(values[0 : 3])
  {
    // The last statement of the block
#pragma acc parallel
    total += values[2]; // behind it
  }
}

static void repeat(int count) {
  while (count-- > 0) {
#pragma acc kernels
    {
      total += count; /* inside */
    }
  }
}

int main(void) {
  int values[3];
  fill(values, 3);
  add(values);
  repeat(4);
  printf("%d\n", total);
  return 0;
}
