#include <omp.h>
#include <stdio.h>
/* Every thread starts the region with the values of the primary thread. */
struct config {
  int level;
  double scale[2];
};
int count = 1;
struct config settings;
int table[2][3];
int *cursor;
#pragma omp threadprivate(count, settings, table, cursor)
int main(void) {
  int sum = 0, same = 0;
  double scaled = 0;
  count = 7;
  settings.level = 3;
  settings.scale[1] = 0.5;
  table[1][2] = 11;
  cursor = &sum;
#pragma omp parallel copyin(count, settings) copyin(table, cursor) num_threads(4) reduction(+ : scaled)
  {
    count += omp_get_thread_num();
#pragma omp atomic
    sum += count + settings.level + table[1][2];
    scaled += settings.scale[1];
#pragma omp critical
    same += cursor == &sum;
  }
  printf("%d %g %d\n", sum, scaled, same);
#pragma omp parallel num_threads(4)
  count = omp_get_thread_num() + 20;
#pragma omp parallel for copyin(count) num_threads(4) reduction(+ : sum)
  for (int i = 0; i < 8; i++)
    sum += count;
  printf("%d %d\n", sum, count);
  return 0;
}
