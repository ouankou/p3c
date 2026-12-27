// Kernels for regions that are not one loop: sequential code, several loops
// with barriers, and the functions of the OpenMP API.
#include <omp.h>
#include <stdio.h>

void sequential_region(void) {
  int x = 3, a[4] = {1, 2, 3, 4};
#pragma omp target map(tofrom : x)
  {
    x += 4;
    for (int i = 0; i < 4; i++)
      a[i] *= x;
  }
  printf("sequential %d %d %d\n", x, a[0], a[3]);
}

void parallel_region(void) {
  int n = 50, a[50], b[50], k, c = 3;
#pragma omp target parallel num_threads(6) map(from : a, b)
  {
    int local = 2;
#pragma omp for private(k) schedule(static)
    for (int i = 0; i < n; i++) {
      k = i * local;
      a[i] = k;
    }
#pragma omp for firstprivate(c) nowait
    for (int i = 0; i < n; i++)
      b[i] = a[n - 1 - i] + c;
#pragma omp barrier
#pragma omp for
    for (int i = 0; i < n; i++)
      a[i] += b[n - 1 - i];
  }
  long s = 0;
  for (int i = 0; i < n; i++)
    s = (s * 31 + a[i] * 7 + b[i]) % 1000003;
  printf("parallel %ld\n", s);
}

void api_functions(void) {
  int seen[4] = {0}, teams = 0, bad = 0, ids[3] = {-1, -1, -1}, right = 0;
#pragma omp target parallel num_threads(4) map(tofrom : seen, bad)
  {
    seen[omp_get_thread_num()] = 1;
    if (omp_get_thread_num() >= omp_get_num_threads()) {
#pragma omp atomic
      bad++;
    }
  }
#pragma omp target teams num_teams(3) map(tofrom : ids, teams)
  {
    ids[omp_get_team_num()] = omp_get_team_num();
    if (omp_get_team_num() == 0)
      teams = omp_get_num_teams();
  }
  for (int i = 0; i < teams && i < 3; i++)
    right += ids[i] == i;
  printf("functions %d %d %d\n", seen[0], bad, right == teams);
}

int main(void) {
  sequential_region();
  parallel_region();
  api_functions();
  return 0;
}
