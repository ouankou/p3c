int count(void) {
  int r = 0;
#pragma omp teams thread_limit(1) reduction(+ : r)
#pragma omp parallel num_threads(4) reduction(+ : r)
  r += 1;
  return r;
}
