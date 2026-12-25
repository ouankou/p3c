// The file for the outlined host functions starts as a copy of the source.
// Device functions and bodies that stay in the source have no place in it.
#include <stdio.h>

static int twice(int x) { return 2 * x; }

int main(void) {
  int values[8], sum = 0;
#pragma omp target teams distribute parallel for map(from : values)
  for (int i = 0; i < 8; i++)
    values[i] = i;
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < 8; i++)
    sum += twice(values[i]);
#pragma omp target parallel for map(tofrom : values)
  for (int i = 0; i < 8; i++)
    values[i] += 1;
  printf("%d %d\n", sum, values[7]);
  return 0;
}
