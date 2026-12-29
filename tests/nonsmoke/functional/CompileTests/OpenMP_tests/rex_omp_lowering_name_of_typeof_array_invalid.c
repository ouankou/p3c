int first(int n, int data[][n]) {
  int r = 0;
  typedef __typeof__(data[0]) row;
  row *p = data;
#pragma omp parallel num_threads(1)
  r = (*p)[0];
  return r;
}
