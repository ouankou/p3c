int main(void) {
  int n = 50, sum = 0;
#pragma omp target teams distribute parallel for map(tofrom : sum)
  for (int i = 0; i < n; i++) {
#pragma omp critical
    sum += i;
  }
  return sum;
}
