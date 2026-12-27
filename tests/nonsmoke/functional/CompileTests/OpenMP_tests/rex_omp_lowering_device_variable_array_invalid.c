int main(void) {
  int x = 1, n = 4;
#pragma omp target map(tofrom : x)
  {
    int buffer[n];
    buffer[n - 1] = x;
    x += buffer[n - 1];
  }
  return x;
}
