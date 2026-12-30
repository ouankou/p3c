void find(int *values, int *found) {
#pragma omp target parallel for map(tofrom : values[0:10], found[0:1])
  for (int i = 0; i < 10; i++)
    if (values[i] == 3) {
      found[0] = i;
#pragma omp cancel for
    }
}
