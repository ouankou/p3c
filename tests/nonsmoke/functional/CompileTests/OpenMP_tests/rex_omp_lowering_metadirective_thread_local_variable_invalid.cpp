int f(int n) {
  int r = 0;
#pragma omp metadirective when(user = {condition(n > 5)} : critical)
  {
    thread_local int count;
    r = ++count;
  }
  return r;
}
