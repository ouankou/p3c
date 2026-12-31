int f(int n) {
  int r = 0;
#pragma omp metadirective when(user = {condition(n > 5)} : single)
  {
    static int count;
    r = ++count;
  }
  return r;
}
