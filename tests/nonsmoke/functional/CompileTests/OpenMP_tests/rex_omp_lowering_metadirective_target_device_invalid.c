void f(int *a, int n) {
#pragma omp target map(tofrom : a[0 : 9])
#pragma omp metadirective when(target_device = {kind(host)} : parallel for)    \
                                   otherwise(simd)
  for (int i = 0; i < 9; ++i)
    a[i] = i;
}
