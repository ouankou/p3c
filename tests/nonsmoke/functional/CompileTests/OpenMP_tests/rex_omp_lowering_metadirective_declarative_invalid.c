int f(int n) {
  static int k;
#pragma omp metadirective when(user = {condition(1)} : threadprivate(k))
  n = 5;
  return k + n;
}
