// The declarations for the kernels come after those of the included headers.
#include <omp.h>

int main() {
  int a[8] = {0};
#pragma omp target map(tofrom : a)
  a[omp_get_team_num()] = 3;
  return a[0] - 3;
}
