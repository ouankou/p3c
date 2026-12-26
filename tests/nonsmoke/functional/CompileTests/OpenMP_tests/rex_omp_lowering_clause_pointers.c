/* Pointer arithmetic and comparisons in clause expressions */
#include <omp.h>
#include <stdio.h>

struct item {
  int size;
  int row[3];
  struct item *next;
};

int threads(void) {
  struct item items[3] = {{1, {1, 2, 3}, 0}, {2, {4, 3, 2}, 0}, {3, {0}, 0}};
  struct item *p = items;
  int values[4] = {1, 2, 3, 4}, *q = values, *none = 0, n = 1, sum = 0;
  const char *text = "abc";
  items[1].next = items;
#pragma omp parallel num_threads((p + 1)->size) reduction(+ : sum)
  sum += omp_get_num_threads();
#pragma omp parallel num_threads(*(q + 2)) reduction(+ : sum)
  sum += 10 * omp_get_num_threads();
#pragma omp parallel num_threads(*(values + n)) reduction(+ : sum)
  sum += 100 * omp_get_num_threads();
#pragma omp parallel num_threads(&values[3] - q) reduction(+ : sum)
  sum += omp_get_num_threads();
#pragma omp parallel num_threads((n + q)[1]) reduction(+ : sum)
  sum += 10 * omp_get_num_threads();
#pragma omp parallel num_threads(*(q + 3 - n)) reduction(+ : sum)
  sum += 100 * omp_get_num_threads();
#pragma omp parallel num_threads(items->row[2]) reduction(+ : sum)
  sum += omp_get_num_threads();
#pragma omp parallel num_threads(*(p + 1)->row) reduction(+ : sum)
  sum += 10 * omp_get_num_threads();
#pragma omp parallel num_threads((p + 1)->next->row[1]) reduction(+ : sum)
  sum += 100 * omp_get_num_threads();
#pragma omp parallel num_threads(*(text + 1) - *text + 1) reduction(+ : sum)
  sum += omp_get_num_threads();
#pragma omp parallel num_threads(p ? *p->row + 1 : 1) reduction(+ : sum)
  sum += 10 * omp_get_num_threads();
#pragma omp parallel if (q + 1 != values) num_threads(3) reduction(+ : sum)
  sum += omp_get_num_threads();
#pragma omp parallel if (none == 0) num_threads(2) reduction(+ : sum)
  sum += 10 * omp_get_num_threads();
#pragma omp parallel if (0 != none) num_threads(2) reduction(+ : sum)
  sum += 100 * omp_get_num_threads();
#pragma omp parallel if (p + 2 < items + 2 || !p) num_threads(2)               \
    reduction(+ : sum)
  sum += 1000 * omp_get_num_threads();
  return sum;
}

int dependences(void) {
  int values[4] = {1, 2, 3, 4}, *q = values;
#pragma omp parallel num_threads(4)
#pragma omp single
  {
#pragma omp task depend(out : *(q + 1)) shared(values)
    values[1] = 10;
#pragma omp taskwait
#pragma omp task depend(in : values[1]) shared(values)
    values[2] = values[1] + 1;
  }
  return values[2];
}

int main(void) {
  omp_set_dynamic(0);
  printf("%d %d\n", threads(), dependences());
  return 0;
}
