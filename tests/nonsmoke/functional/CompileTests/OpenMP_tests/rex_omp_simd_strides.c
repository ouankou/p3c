#include <stdio.h>

// Loops that don't count up by one run without vector instructions.

static void show(const char *name, const float *values) {
  printf("%s:", name);
  for (int i = 0; i < 32; ++i)
    printf(" %g", values[i]);
  printf("\n");
}

int main(void) {
  float input[32], output[32];
  for (int i = 0; i < 32; ++i) {
    input[i] = i * 1.5f;
    output[i] = -1;
  }

#pragma omp simd
  for (int index = 0; index < 32; index += 2)
    output[index] = input[index];
  show("step", output);

#pragma omp simd
  for (int index = 31; index >= 0; --index)
    output[index] = input[index] + 1;
  show("down", output);

  float sum = 0;
#pragma omp simd reduction(+ : sum)
  for (int index = 30; index > 0; index -= 3)
    sum += input[index];
  printf("sum: %g\n", sum);
  return 0;
}
