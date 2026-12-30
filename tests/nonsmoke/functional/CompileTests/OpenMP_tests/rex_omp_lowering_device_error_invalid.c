int main(void) {
  int x = 0;
#pragma omp target map(tofrom : x)
  {
#pragma omp error at(execution) severity(warning) message("device")
    x = 1;
  }
  return x;
}
