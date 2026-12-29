int count(int n, int data[][n]) {
  int(*p)[n] = data;
#pragma omp parallel num_threads(1)
  {
    __typeof__(*p++) a;
    a[0] = 1;
  }
  return p - data;
}
