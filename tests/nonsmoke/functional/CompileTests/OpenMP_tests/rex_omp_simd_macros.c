// Vector loops with macros in their expressions
#include <stdio.h>

#define COUNT 100
#define SCALE 2.5
#define OFFSET 3
#define ELEMENT(array, index) array[(index)]
#define TWICE(value) ((value) + (value))

double inputs[COUNT], results[COUNT];
int numbers[COUNT];

int main(void) {
  for (int i = 0; i < COUNT; ++i) {
    inputs[i] = i;
    numbers[i] = i;
  }
#pragma omp simd
  for (int i = 0; i < COUNT; ++i)
    results[i] = SCALE * inputs[i] + ELEMENT(inputs, i);
#pragma omp simd
  for (int i = 0; i < COUNT; ++i)
    numbers[i] = TWICE(numbers[i]) * OFFSET + OFFSET;
#pragma omp parallel for simd num_threads(2)
  for (int i = 0; i < COUNT; ++i)
    inputs[i] = results[i] - SCALE;
  double sum = 0;
#pragma omp simd reduction(+ : sum)
  for (int i = 0; i < COUNT; ++i)
    sum += SCALE * inputs[i];
  int total = 0;
#pragma omp simd reduction(+ : total)
  for (int i = 0; i < COUNT; ++i)
    total += OFFSET;
  for (int i = 0; i < COUNT; ++i)
    total += numbers[i];
  printf("%g %d\n", sum, total);
}
