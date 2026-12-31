int main(void) {
  int a[9] = {1};
#pragma omp parallel for ordered(1)
  for (int *p = a + 1; p < a + 9; p++) {
#pragma omp ordered depend(sink : p - 1)
    p[0] = p[-1];
#pragma omp ordered depend(source)
  }
  return a[8] - 1;
}
