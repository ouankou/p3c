int f(int n) {
  int r = 0;
#pragma omp metadirective when(user = {condition(n > 5)} : single)
  {
    if (n == 7)
      goto end;
    r = 1;
  end:;
  }
  return r;
}
