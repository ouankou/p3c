#include <stdio.h>

// Loops that count down by adding, or up by subtracting, a negative number
int main(void) {
  int s[8] = {0}, m = -2;
#pragma omp parallel for reduction(+ : s[0])
  for (int i = 10; i > 0; i += -1)
    s[0] += i * i;
#pragma omp parallel for reduction(+ : s[1])
  for (int i = 0; i < 10; i -= -1)
    s[1] += i * i;
#pragma omp parallel for reduction(+ : s[2])
  for (int i = 10; i >= 0; i += m)
    s[2] += i * i;
#pragma omp parallel for reduction(+ : s[3])
  for (int i = 0; i <= 10; i -= m)
    s[3] += i * i;
#pragma omp parallel for reduction(+ : s[4]) collapse(2)
  for (int i = 10; i >= 0; i = i + m)
    for (int j = 3; j > 0; j = -1 + j)
      s[4] += i * i + j;
#pragma omp parallel
#pragma omp single
#pragma omp taskloop reduction(+ : s[5])
  for (int i = 10; i >= 0; i += m)
    s[5] += i * i;
#pragma omp simd reduction(+ : s[6])
  for (int i = 10; i >= 0; i += -2)
    s[6] += i * i;
#pragma omp parallel for reduction(+ : s[7]) schedule(dynamic, 2)
  for (long i = 10; i != 0; i += -1)
    s[7] += i * i;
  for (int i = 0; i < 8; i++)
    printf("%d ", s[i]);
  printf("\n");
}
