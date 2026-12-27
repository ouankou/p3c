// Reductions of arrays and of parts of arrays
#include <stdio.h>

typedef double row[3];

static void whole_arrays(void) {
  int a[4] = {1, 2, 3, 4};
#pragma omp parallel for num_threads(2) reduction(+ : a)
  for (int i = 0; i < 40; i++)
    a[i % 4] += i;
  double b[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int m[3] = {5, 5, 5};
#pragma omp parallel num_threads(3) reduction(+ : b) reduction(max : m)
  {
    for (int i = 0; i < 2; i++)
      for (int j = 0; j < 3; j++)
        b[i][j] += 1;
    m[1] = 9;
  }
  row t[2] = {{1, 2, 3}};
#pragma omp parallel for num_threads(3) reduction(+ : t)
  for (int i = 0; i < 9; i++)
    t[i & 1][i % 3]++;
  printf("whole %d %d %d %d", a[0], a[1], a[2], a[3]);
  printf(" %g %g %d %d", b[0][0], b[1][2], m[0], m[1]);
  printf(" %g %g %g\n", t[0][0], t[0][1], t[1][1]);
}

static void parts_of_arrays(int n) {
  int a[6] = {1, 1, 1, 1, 1, 1}, s[3] = {0};
  unsigned u[3] = {7, 7, 7};
#pragma omp parallel for num_threads(2) reduction(* : a[n:])                   \
    reduction(min : u[:n])
  for (int i = 0; i < 6; i++) {
    a[2 + i % 4] *= 2;
    if (u[i % n] > i)
      u[i % n] = i;
  }
#pragma omp parallel for num_threads(2) reduction(+ : a[:])
  for (int i = 0; i < 6; i++)
    a[i]++;
#pragma omp parallel num_threads(2)
#pragma omp for reduction(+ : s[2])
  for (int i = 0; i < 10; i++)
    s[2] += i;
  int t[2][3] = {{1}};
#pragma omp parallel for num_threads(2) reduction(+ : t[1][1:2])
  for (int i = 0; i < 12; i++)
    t[1][i % 2 + 1] += i;
  for (int i = 0; i < 6; i++)
    printf("%s%d", i == 0 ? "parts " : " ", a[i]);
  printf(" %u %u %u %d %d", u[0], u[1], u[2], s[1], s[2]);
  printf(" %d %d %d\n", t[0][0], t[1][1], t[1][2]);
}

static void pointers(int n, int *p, row *t, long v[n][n]) {
#pragma omp parallel for num_threads(2) reduction(+ : p[1:n], t[:n][:])        \
    reduction(+ : v[:n][:n])
  for (int i = 0; i < 30; i++) {
    p[i % n + 1] += i;
    t[i % n][i % 3] += i;
    v[i % n][i % n] += 2 * i;
  }
#pragma omp parallel num_threads(2) reduction(+ : v[1:n - 1][:])
  {
    long (*w)[n] = v + 1;
    w[0][1] += 1;
  }
}

static void variable_bounds(int n) {
  int b[n];
  for (int i = 0; i < n; i++)
    b[i] = 7;
#pragma omp parallel num_threads(2) reduction(& : b)
  b[1] &= 5;
  printf("variable %d %d\n", b[0], b[1]);
}

static void nested_constructs(void) {
  int a[4] = {0}, count = 0;
  int *p = a;
#pragma omp parallel num_threads(2) reduction(+ : p[0:4])
  {
#pragma omp for reduction(+ : p[0:4])
    for (int i = 0; i < 8; i++)
      p[i & 3] += i;
#pragma omp single
#pragma omp task shared(p)
    p[3] += 1;
  }
#pragma omp parallel sections num_threads(2) reduction(+ : a, count)
  {
#pragma omp section
    {
      a[0] -= 1;
      count++;
    }
#pragma omp section
    {
      a[1] -= 2;
      count++;
    }
  }
  printf("nested %d %d %d %d %d\n", a[0], a[1], a[2], a[3], count);
}

// The lowering declares variables with such names itself.
void generated_names(int n) {
  int _p_i[n], x[n], x_ap[n];
  for (int i = 0; i < n; i++)
    _p_i[i] = x[i] = x_ap[i] = i;
#pragma omp parallel num_threads(2) reduction(+ : _p_i, x, x_ap)
  for (int i = 0; i < n; i++) {
    _p_i[i] += 1;
    x[i] += 2;
    x_ap[i] += 3;
  }
  printf("names %d %d %d", _p_i[n - 1], x[n - 1], x_ap[n - 1]);
  int _p_x__first = 1;
#pragma omp parallel num_threads(2) reduction(+ : x[1 : 2])
  {
    int _p_x__count = 1, _p_x__copy = 2;
    x[_p_x__count] += _p_x__first;
    x[_p_x__copy] += _p_x__count;
  }
  printf(" %d %d\n", x[1], x[2]);
}

int main(void) {
  whole_arrays();
  parts_of_arrays(2);
  int p[5] = {1, 2, 3, 4, 5};
  row t[2] = {{1, 2, 3}};
  long v[2][2] = {{0}};
  pointers(2, p, t, v);
  printf("pointers %d %d %d %d", p[0], p[1], p[2], p[3]);
  printf(" %g %g %g", t[0][0], t[0][1], t[1][2]);
  printf(" %ld %ld %ld\n", v[0][0], v[1][0], v[1][1]);
  variable_bounds(3);
  nested_constructs();
  generated_names(5);
  return 0;
}
