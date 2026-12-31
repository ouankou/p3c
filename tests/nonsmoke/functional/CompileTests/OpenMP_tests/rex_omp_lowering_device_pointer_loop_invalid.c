int main(void) {
  int a[9], sum = 0;
#pragma omp target parallel for reduction(+ : sum) map(tofrom : a)
  for (int *p = a; p < a + 9; p++)
    sum++;
  return sum;
}
