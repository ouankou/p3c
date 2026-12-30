// The factor of a partial clause is optional.
int main(void) {
  int sum = 0;
#pragma omp unroll partial
  for (int i = 0; i < 8; i++)
    sum += i;
#pragma omp unroll partial(2)
  for (int i = 0; i < 8; i++)
    sum += i;
  return sum != 56;
}
