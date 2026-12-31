int main(void) {
  int a[9], sum = 0;
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (int *p = a; p < a + 9; p++)
    for (int *q = p; q < a + 9; q++)
      sum++;
  return sum;
}
