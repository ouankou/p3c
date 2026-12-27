void fill(int n, int *data) {
  int value = 10;
#pragma omp target map(from : data[0 : n])
#pragma omp simd linear(value : 2)
  for (int i = 0; i < n; i++)
    data[i] = value;
}
