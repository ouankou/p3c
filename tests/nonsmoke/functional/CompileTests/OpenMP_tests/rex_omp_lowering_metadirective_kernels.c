// Metadirectives around kernels and in target regions
#include <omp.h>
#include <stdio.h>

enum { N = 100 };

static int errors = 0;

static void check(const char *what, const int *values, int factor, int offset) {
  int wrong = 0;
  for (int i = 0; i < N; ++i)
    wrong += values[i] != i * factor + offset;
  if (wrong != 0) {
    printf("%s: %d wrong elements\n", what, wrong);
    ++errors;
  }
}

// Each variant shows that the program chose it.
static void choose(int n, int factor, int offset) {
  int values[N] = {0};
#pragma omp metadirective when(                                                \
        user = {condition(n > 10)} : target teams distribute                   \
            parallel for map(tofrom : values))                                 \
        when(user = {condition(n > 5)} : target parallel for map(              \
                     from : values)) otherwise(parallel for private(offset))
  for (int i = 0; i < N; ++i)
    values[i] = i * factor + (n > 5 ? offset : 1);
  check("a kernel or not", values, factor, n > 5 ? offset : 1);
}

// Target regions run on a device.
static void devices(int n) {
  int values[N] = {0};
#pragma omp target map(tofrom : values)
#pragma omp metadirective when(                                                \
        device = {kind(host)} : parallel for private(n))                       \
        when(device = {arch("amdgcn")} : parallel for private(n))              \
                 otherwise(teams distribute parallel for)
  for (int i = 0; i < N; ++i)
    values[i] = i + n;
  check("a region without a selected device", values, 1, n);
#pragma omp target teams map(tofrom : values)
#pragma omp metadirective when(                                                \
        construct = {target, teams},                                           \
            device = {arch("nvptx")} : distribute parallel for)                \
            when(device = {kind(                                               \
                         nohost, gpu)} : distribute parallel for private(n))
  for (int i = 0; i < N; ++i)
    values[i] += n * 2;
  check("two selectors", values, 1, n * 3);
}

static void target_devices(int device) {
  int values[N] = {0}, number = 3;
#pragma omp metadirective when(                                                \
        target_device = {device_num(device), kind(nohost)} : target            \
            parallel for map(tofrom : values))                                 \
        when(target_device =                                                   \
                 {kind(host),                                                  \
                      device_num(device)} : parallel for firstprivate(number)) \
                 otherwise(single)
  for (int i = 0; i < N; ++i)
    values[i] = i * number;
  check("the number of a device", values, number, 0);
}

int main(void) {
  choose(20, 2, 3);
  choose(7, 3, 4);
  choose(1, 4, 5);
  devices(6);
  target_devices(omp_get_initial_device());
  return errors != 0;
}
