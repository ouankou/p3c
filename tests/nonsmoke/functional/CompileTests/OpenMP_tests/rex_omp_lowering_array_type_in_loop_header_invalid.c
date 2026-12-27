int count(int n) {
  int r = 0;
#pragma omp parallel num_threads(2)
#pragma omp for reduction(+ : r)
  for (int i = 0; i < (int)sizeof(char[n]); i++)
    r++;
  return r;
}
