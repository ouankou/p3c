// Arrays with variable bounds in kernels.
#include <stdio.h>

double parameters(int n, int m, int l, double c[n][m][l], double (*d)[m]) {
  double s = 0, b[m], e[2][n];
  int keep = m;
  for (int j = 0; j < m; j++)
    b[j] = j;
  for (int j = 0; j < n; j++)
    e[0][j] = e[1][j] = j;
  // The arrays keep the bounds that they were declared with.
  m = 1;
  l = 2;
#pragma omp target teams distribute parallel for                               \
    map(tofrom : c[0 : n][0 : keep][0 : 3], d[0 : n]) reduction(+ : s)
  for (int i = 0; i < n; i++) {
    double *row = c[i][keep - 1];
    double *other = d[i];
    for (int j = 0; j < keep; j++) {
      c[i][j][2] += b[j] + e[1][i];
      d[i][j] = c[i][j][(int)b[1]] + e[(int)b[0]][i];
      s += d[i][j];
    }
    row[0] = i;
    other[1] = 7;
  }
  return s + e[1][2];
}

void local_arrays(void) {
  int n = 4, m = 6;
  double a[n][m], x[3][n][2];
  float store[n][m], (*q)[m] = store;
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      a[i][j] = store[i][j] = i * j;
  for (int i = 0; i < 24; i++)
    x[i / 8][i / 2 % 4][i % 2] = i;
#pragma omp target teams distribute parallel for collapse(2) map(tofrom : a)
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      a[i][j] += j;
#pragma omp target data map(tofrom : a[1 : 2][0 : m], q[0 : n]) map(to : x)
  {
    n = 3;
#pragma omp target teams distribute parallel for collapse(2)                   \
    map(tofrom : q[0 : 4])
    for (int i = 1; i < n; i++)
      for (int j = 0; j < m; j++) {
        double *p = &a[i][j];
        *p += x[2][i][1];
        ++a[i][j];
        q[i][j] = a[i][j]--;
        if (i == 2)
          q[i + 1][j] = -1;
      }
#pragma omp target map(tofrom : q[0 : 4])
    q[0][2] = sizeof(x[0][0]);
#pragma omp target update from(q[0 : 1])
    printf("local %g\n", store[0][2]);
  }
  double s = 0;
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < m; j++)
      s = s * 0.9 + a[i][j] + 3 * store[i][j];
  printf("local %g\n", s);
}

// Only operands with a variable size are evaluated.
void subscripts(int n, int m, int a[n][m], int b[n][m], int c[n][m][4]) {
  int r[9] = {0};
#pragma omp target map(tofrom : a[0 : n], r) map(to : b[0 : n], c[0 : n])
  {
    int i = 0, j = 0;
    r[0] = sizeof(a[i++]);
    r[1] = sizeof(a[i++][j++]);
    r[2] = sizeof(c[i++]);
    r[3] = sizeof(c[i++][j++]);
    r[4] = i;
    r[5] = j;
    r[6] = a[b[1][0]][b[0][1]];
    a[b[a[0][1]][1]][a[0][0]] = 5;
    a[c[1][b[0][1]][3]][4] = 7;
  }
  for (int i = 0; i < 7; i++)
    printf("%d ", r[i]);
  for (int i = 0; i < n * m; i++)
    printf("%d ", a[i / m][i % m]);
  printf("\n");
}

int main(void) {
  double c[6][5][3], d[6][5];
  for (int i = 0; i < 90; i++)
    c[i / 15][i / 3 % 5][i % 3] = i * 0.5;
  double s = parameters(6, 5, 3, c, d);
  for (int i = 0; i < 90; i++)
    s = s * 0.99 + c[i / 15][i / 3 % 5][i % 3];
  for (int i = 0; i < 30; i++)
    s = s * 0.99 + d[i / 5][i % 5];
  printf("parameters %g\n", s);
  local_arrays();
  int x[3][5], y[3][5], z[3][5][4];
  for (int i = 0; i < 60; i++) {
    x[i / 20][i / 4 % 5] = (i / 20 + i / 4 % 5) % 3;
    y[i / 20][i / 4 % 5] = (i / 20 * 2 + i / 4 % 5) % 3;
    z[i / 20][i / 4 % 5][i % 4] = i % 3;
  }
  subscripts(3, 5, x, y, z);
  return 0;
}
