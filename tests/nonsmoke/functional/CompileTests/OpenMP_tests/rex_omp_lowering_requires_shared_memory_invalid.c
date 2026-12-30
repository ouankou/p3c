#pragma omp requires unified_shared_memory

int main(void) {
  int data[4] = {0};
#pragma omp target map(tofrom : data)
  data[1] = 0;
  return data[1];
}
