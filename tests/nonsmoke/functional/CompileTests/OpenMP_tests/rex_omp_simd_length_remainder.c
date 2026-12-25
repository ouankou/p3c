/* The iterations that do not fill a vector run in a loop after the vector loop. */
void rex_omp_simd_length_remainder(float *input, float *output) {
#pragma omp simd
  for (int index = 0; index < 18; ++index)
    output[index] = input[index];
}
