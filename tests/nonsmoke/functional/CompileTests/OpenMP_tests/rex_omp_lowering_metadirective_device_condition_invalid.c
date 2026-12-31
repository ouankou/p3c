void f(int *a, int n) {
#pragma omp target if (n > 5) map(tofrom : a[0 : 9])
#pragma omp metadirective when(device = {kind(host)} : parallel for)           \
                                   otherwise(simd)
  for (int i = 0; i < 9; ++i)
    a[i] = i;
}
