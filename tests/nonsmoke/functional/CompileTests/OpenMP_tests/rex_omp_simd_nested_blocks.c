// Vector loops that use the variables of several blocks
#include <stdio.h>

typedef float row[16];
struct pair {
  float first, second;
};

float scale = 3.0f, shift = 1.0f;

static float run(float *scale, int n) {
  row values, results;
  float total = 0;
  for (int i = 0; i < 16; ++i)
    values[i] = i;
  for (int k = 0; k < 3; ++k) {
    float shift = k * 2.0f;
    float *scale = values;
    if (k != 1) {
      struct pair weights = {k + 1.0f, 2.0f};
      float first = weights.first;
      {
#pragma omp simd
        for (int i = 0; i < n; ++i)
          results[i] = scale[i] * first + shift;
      }
#pragma omp simd reduction(+ : total)
      for (int i = 0; i < n; ++i)
        total += results[i];
    }
  }
#pragma omp simd
  for (int i = 0; i < n; ++i)
    results[i] = values[i] * shift + scale[i];
  for (int k = 0; k < 2; ++k)
#pragma omp simd reduction(+ : total)
    for (int i = 0; i < n; ++i)
      total += results[i];
  return total;
}

int main(void) {
  float factors[16];
  for (int i = 0; i < 16; ++i)
    factors[i] = scale + i;
  printf("%g %g\n", run(factors, 16), run(factors, 7));
  return 0;
}
