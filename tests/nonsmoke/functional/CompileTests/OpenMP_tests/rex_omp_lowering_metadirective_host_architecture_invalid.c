void f(int *a) {
#pragma omp metadirective when(device = {arch(x86_64)} : simd)                 \
    otherwise(parallel for)
  for (int i = 0; i < 9; ++i)
    a[i] = i;
}
