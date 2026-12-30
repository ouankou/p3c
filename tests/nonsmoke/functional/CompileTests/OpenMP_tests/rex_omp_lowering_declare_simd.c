#include <stdio.h>

// The directives stay with the functions, whose vector versions Clang makes
#pragma omp declare simd uniform(scale) linear(index : 1) simdlen(4) notinbranch
#pragma omp declare simd inbranch
static double weight(double value, double scale, int index) {
  return value * scale + index;
}

#pragma omp declare simd
extern float half(float value);

float half(float value) { return value / 2; }

int main(void) {
  double values[64], sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (int i = 0; i < 64; i++) {
    values[i] = weight(i, 2, i) + half(i);
    sum += values[i];
  }
  printf("%g %g\n", values[63], sum);
  return 0;
}
