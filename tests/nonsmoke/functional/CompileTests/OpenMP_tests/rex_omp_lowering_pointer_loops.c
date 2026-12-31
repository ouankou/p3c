#include <stdio.h>

// Loops over pointers in other directives and with other steps
#define N 40
static void reductions(void) {
  double a[40];
  const char *text = "hello world, this is text";
  int words = 0;
  double *p;
#pragma omp parallel for private(p)
  for (p = a; p < &a[40]; p++)
    *p = (p - a) * 0.5;
#pragma omp parallel for reduction(+ : words) schedule(guided)
  for (const char *c = text; c < text + 25; ++c)
    words += *c == ' ';
  double sum = 0;
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (int i = 0; i < 3; i++)
    for (double *q = a; q <= a + 39; q += 3)
      sum += *q * i;
#pragma omp parallel
#pragma omp single
#pragma omp taskloop reduction(+ : sum)
  for (double *q = a; q < a + 40; q++)
    sum += *q;
#pragma omp simd reduction(+ : sum)
  for (double *q = a; q < a + 40; q++)
    sum += *q;
  printf("%d %.1f\n", words, sum);
}

int main(void) {
  reductions();
  int a[N], *p;
  long sum = 0;
#pragma omp parallel for
#pragma omp tile sizes(4)
  for (int *q = a; q < a + N; q++)
    *q = q - a;
#pragma omp tile sizes(3)
  for (p = a; p < a + N; p++)
    sum += *p;
  printf("%ld\n", sum);
#pragma omp unroll partial(2)
  for (p = a; p < a + N; p += 3)
    sum += *p;
  printf("%ld %d\n", sum, (int)(p - a));
#pragma omp parallel for reduction(+ : sum)
#pragma omp unroll partial(4)
  for (int *q = a + N - 1; q >= a; q -= 2)
    sum += *q;
  printf("%ld\n", sum);
  int step = -3;
#pragma omp parallel for reduction(+ : sum) ordered
  for (p = a + N - 1; p > a; p += step) {
#pragma omp ordered
    sum = sum + *p;
  }
  printf("%ld\n", sum);
#pragma omp parallel num_threads(3)
  {
    int *mine = a;
#pragma omp for nowait schedule(static)
    for (p = mine; p < mine + N; ++p)
#pragma omp atomic
      sum += *p;
#pragma omp sections
    {
#pragma omp section
#pragma omp atomic
      sum++;
    }
  }
  printf("%ld\n", sum);
#pragma omp parallel for lastprivate(p)
  for (p = a; N - 1 + a >= p; p = p + 7)
    ;
  printf("%d\n", (int)(p - a));
}
