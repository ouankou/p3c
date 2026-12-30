int main(void) {
  int x = 1;
#pragma omp teams distribute parallel for firstprivate(x) lastprivate(x)
  for (int i = 0; i < 10; i++)
    x += i;
  return x;
}
