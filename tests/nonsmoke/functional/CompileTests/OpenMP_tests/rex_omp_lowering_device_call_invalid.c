#pragma omp declare target
int twice(int x) { return 2 * x; }
#pragma omp end declare target

int main(void) {
  int x = 1;
#pragma omp target map(tofrom : x)
  x = twice(x);
  return x;
}
