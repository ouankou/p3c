void rex_omp_simd_decreasing_invalid(float *input, float *output) {
#pragma omp simd
  for (int index = 31; index >= 0; --index)
    output[index] = input[index];
}
