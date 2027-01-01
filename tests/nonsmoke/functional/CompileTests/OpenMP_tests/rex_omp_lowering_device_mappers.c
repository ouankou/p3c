// Mappers for the parts of objects.
#include <stdio.h>
#include <stdlib.h>
typedef struct {
  int n;
  double *v;
  double w[2];
} vec;
#pragma omp declare mapper(vec x) map(x, x.v[0 : x.n])
#pragma omp declare mapper(part : vec x) map(x.n, x.v[0 : x.n])
int main(void) {
  vec a = {3, malloc(3 * sizeof(double)), {0, 0}}, b[4], *c = b;
  int k = 2;
  for (int i = 0; i < 3; i++)
    a.v[i] = i;
  for (int j = 0; j < 4; j++) {
    b[j].n = j + 1;
    b[j].v = calloc(4, sizeof(double));
    b[j].w[0] = j;
  }
#pragma omp target map(tofrom : a)
  {
    a.v[1] += a.n;
    a.w[1] = 4;
  }
  printf("%g %g\n", a.v[1], a.w[1]);
#pragma omp target map(to : k) map(tofrom : b) map(tofrom : a)
  {
    b[2].v[k] = 5;
    b[3].w[1] = b[2].w[0];
    a.v[0] = k;
  }
  printf("%g %g %g\n", b[2].v[2], b[3].w[1], a.v[0]);
#pragma omp target map(tofrom : c[1 : 3]) map(to : k)
  {
    c[2].v[k] += 5;
    c[3].w[0] = k;
  }
  printf("%g %g\n", b[2].v[2], b[3].w[0]);
#pragma omp target map(mapper(part), tofrom : a)
  {
    a.v[2] = a.n;
    a.n = 2;
  }
  printf("%g %d\n", a.v[2], a.n);
#pragma omp target map(mapper(part), tofrom : c[1 : 2]) map(to : k)
  {
    c[1].v[0] = k;
    c[2].v[2] = c[2].n;
  }
  printf("%g %g\n", b[1].v[0], b[2].v[2]);
#pragma omp target data map(tofrom : c[0 : 4])
#pragma omp target
  c[3].v[3] = 11;
  printf("%g\n", b[3].v[3]);
  for (int j = 0; j < 4; j++)
    free(b[j].v);
  free(a.v);
}
