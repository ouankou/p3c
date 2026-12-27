// Directives for data on the device.
#include <stdio.h>
#include <stdlib.h>

static long digest(const int *values, int count) {
  long result = 0;
  for (int i = 0; i < count; i++)
    result = (result * 31 + values[i]) % 1000003;
  return result;
}

void data_region(void) {
  int n = 50, *x = malloc(n * sizeof *x), *y = malloc(n * sizeof *y);
  for (int i = 0; i < n; i++) {
    x[i] = i;
    y[i] = 100 - i;
  }
#pragma omp target data map(to : x[0 : n]) map(tofrom : y[0 : n])
  {
#pragma omp target teams distribute parallel for
    for (int i = 0; i < n; i++)
      y[i] += 2 * x[i];
#pragma omp target parallel for
    for (int i = 0; i < n; i++)
      y[i] *= 2;
  }
  printf("region %ld\n", digest(y, n));
  free(x);
  free(y);
}

void enter_and_exit(void) {
  int n = 30, *a = malloc(sizeof(int) * n);
  for (int i = 0; i < n; i++)
    a[i] = i;
#pragma omp target enter data map(to : a[0 : n])
#pragma omp target teams distribute parallel for
  for (int i = 0; i < n; i++)
    a[i] *= 2;
#pragma omp target update from(a[3 : 2])
  int early = a[4];
#pragma omp target exit data map(from : a[0 : n])
  printf("enter %d %ld\n", early, digest(a, n));
  free(a);
}

void conditions(void) {
  int a[10], n = 10, yes = 1, no = 0;
  for (int i = 0; i < n; i++)
    a[i] = i;
#pragma omp target data map(tofrom : a) if (yes)
  {
#pragma omp target teams distribute parallel for
    for (int i = 0; i < n; i++)
      a[i] += 1;
#pragma omp target update from(a) if (target update : yes)
    printf("conditions %d\n", a[3]);
  }
#pragma omp target data map(tofrom : a) if (no)
  {
    a[3] = 77;
  }
#pragma omp target enter data map(to : a) if (no)
#pragma omp target exit data map(from : a) if (no)
#pragma omp target enter data map(to : a[0 : 5]) if (yes) nowait
#pragma omp taskwait
#pragma omp target update to(a[2 : 2]) if (no)
#pragma omp target exit data map(release : a[0 : 5])
#pragma omp target enter data map(alloc : a)
#pragma omp target exit data map(delete : a)
  printf("conditions %d %d\n", a[3], a[9]);
}

void device_addresses(void) {
  int n = 8, *q = malloc(n * sizeof(int)), a[8];
#pragma omp target enter data map(alloc : q[0 : n])
#pragma omp target data use_device_ptr(q)
  {
#pragma omp target teams distribute parallel for is_device_ptr(q)
    for (int i = 0; i < n; i++)
      q[i] = i * 3;
  }
#pragma omp target exit data map(from : q[0 : n])
#pragma omp target data map(from : a) use_device_addr(a)
  {
#pragma omp target teams distribute parallel for has_device_addr(a)
    for (int i = 0; i < n; i++)
      a[i] = i * 5;
  }
  printf("addresses %ld %ld\n", digest(q, n), digest(a, n));
  free(q);
}

void pointers(void) {
  int a[8] = {1, 2, 3}, s = 0, *p = a;
#pragma omp target data map(to : a)
  {
#pragma omp target map(tofrom : s)
    s += p[2];
#pragma omp target map(tofrom : s) firstprivate(p)
    s += p != 0;
  }
#pragma omp target map(to : p) map(to : p[0 : 8]) map(tofrom : s)
  s += p[1];
#pragma omp target map(to : p) map(tofrom : s)
  s += p != 0;
  printf("pointers %d\n", s);
}

int main(void) {
  data_region();
  enter_and_exit();
  conditions();
  device_addresses();
  pointers();
  return 0;
}
