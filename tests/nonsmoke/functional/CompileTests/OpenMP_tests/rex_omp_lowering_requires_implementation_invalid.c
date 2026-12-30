#pragma omp requires ext_special

int main(void) {
  int sum = 0;
#pragma omp parallel reduction(+ : sum)
  sum += 1;
  return sum == 0;
}
