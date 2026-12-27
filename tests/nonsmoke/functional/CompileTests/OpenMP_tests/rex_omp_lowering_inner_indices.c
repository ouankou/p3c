/* A clause can name the index of a loop inside of the associated one. */
#include <stdio.h>

int main(void) {
  int j = -1, k = 100, cells[6];
#pragma omp parallel for lastprivate(j) num_threads(2)
  for (int i = 0; i < 6; i++) {
    for (j = 0; j < 3; j++)
      cells[i] = j;
    j += i;
  }
  printf("%d\n", j);
#pragma omp parallel for reduction(+ : k) num_threads(2)
  for (int i = 0; i < 6; i++)
    for (k = 0; k < 3; k++)
      cells[i] += k;
  printf("%d\n", k);
#pragma omp parallel num_threads(2)
#pragma omp for lastprivate(j)
  for (int i = 0; i < 6; i++) {
    for (j = 0; j < 3; j++)
      cells[i] += j;
    j += 2 * i;
  }
  printf("%d %d\n", j, cells[0] + cells[5]);
  return 0;
}
