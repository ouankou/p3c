int main(void) {
  int n = 8, values[n], sum = 0;
  for (int i = 0; i < n; i++)
    values[i] = i;
#pragma omp target teams distribute parallel for firstprivate(values)          \
    reduction(+ : sum)
  for (int i = 0; i < n; i++) {
    values[i] += i;
    sum += values[i];
  }
  return sum - 56;
}
