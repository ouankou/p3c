/* Each construct runs on the device that its clause names.  Several of them can
   stand in one scope. */
void rex_omp_lowering_device_clause(int *a, int *b, int first) {
#pragma omp target map(tofrom : a[0 : 8]) device(first)
#pragma omp parallel for
  for (int i = 0; i < 8; i++)
    a[i] += 1;
#pragma omp target map(tofrom : b[0 : 8]) device(device_num : first + 1)
#pragma omp parallel for
  for (int i = 0; i < 8; i++)
    b[i] += 2;
#pragma omp target teams distribute parallel for map(tofrom : a[0 : 8])        \
    device(first + 2)
  for (int i = 0; i < 8; i++)
    a[i] += 1;
#pragma omp target data map(to : a[0 : 8]) device(first + 3)
  {
#pragma omp target update from(a[0 : 8]) device(first + 4)
  }
}
