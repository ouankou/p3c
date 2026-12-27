int main(void) {
  int a[10], n = 10;
#pragma omp target map(from : a)
  {
    int factor = 3 * n;
#pragma omp parallel for
    for (int i = 0; i < n; i++)
      a[i] = i * factor;
  }
  return a[0];
}
