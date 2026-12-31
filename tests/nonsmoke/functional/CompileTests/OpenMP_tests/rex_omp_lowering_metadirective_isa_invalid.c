void f(int *a) {
#pragma omp metadirective when(device = {isa("avx512f")} : simd)               \
    otherwise(parallel for)
  for (int i = 0; i < 9; ++i)
    a[i] = i;
}
