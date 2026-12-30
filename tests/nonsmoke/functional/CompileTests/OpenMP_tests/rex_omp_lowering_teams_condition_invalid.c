int main(void) {
  int n = 4, x = 0;
#pragma omp target teams if (teams : n > 5) map(tofrom : x)
  x = 1;
  return x - 1;
}
