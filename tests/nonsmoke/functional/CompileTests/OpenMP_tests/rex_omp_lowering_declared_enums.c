#include <stdio.h>

// An enumeration without a definition in a program that is copied for a device
enum later : short;
static enum later value;

static int isSet(const enum later *pointer) { return *pointer != 0; }

int main(void) {
  int sum = 2;
#pragma omp target map(tofrom : sum)
  sum += 1;
  printf("%d %d %d\n", sum, isSet(&value), (int)sizeof(value));
  return 0;
}
