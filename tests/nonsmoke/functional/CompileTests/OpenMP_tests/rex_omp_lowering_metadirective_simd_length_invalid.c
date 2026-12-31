void f(int *a, int n) {
  int i;
#pragma omp simd simdlen(4)
  for (i = 0; i < n; ++i) {
#pragma omp metadirective when(construct = {simd(simdlen(8))} : ordered simd)  \
    otherwise(nothing)
    a[i] = i;
  }
}
