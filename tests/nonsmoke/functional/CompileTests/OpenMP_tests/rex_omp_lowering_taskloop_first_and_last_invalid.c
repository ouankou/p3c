int first_and_last(int n) {
  int x = 1;
#pragma omp taskloop firstprivate(x) lastprivate(x)
  for (int i = 0; i < n; i++)
    x += i;
  return x;
}
