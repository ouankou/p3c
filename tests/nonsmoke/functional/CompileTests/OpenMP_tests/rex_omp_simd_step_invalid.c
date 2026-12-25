void rex_omp_simd_step_invalid(float *input, float *output) {
#pragma omp simd
  for (int index = 0; index < 32; index += 2)
    output[index] = input[index];
}
