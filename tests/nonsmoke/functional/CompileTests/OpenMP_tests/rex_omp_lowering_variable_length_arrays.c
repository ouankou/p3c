// The bounds of an array are evaluated once, where the array is declared.  The
// functions for the regions declare the type again with the same bounds.
#include <stdio.h>
#include <stdlib.h>

struct point {
  int x, y;
};

static int calls;

static int next(void) { return ++calls + 2; }

static int shared_arrays(int n) {
  int a[n], b[n + 1];
  double grid[2][n][next()];
  int r = 0;
  n = 1;
#pragma omp parallel num_threads(2)
  {
#pragma omp for
    for (int i = 0; i < 3; i++) {
      a[i] = i;
      b[i + 1] = i;
      grid[1][i][2] = i;
    }
#pragma omp single
    r = a[2] + b[3] + grid[1][2][2] + sizeof(a) + sizeof b + sizeof(grid);
  }
  return r;
}

static int named_types(int n) {
  typedef int row[n];
  typedef row rows[2];
  row a[2];
  rows b;
  int r = 0;
  n = 1;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    a[1][2] = 3;
    b[1][2] = 4;
    r = a[1][2] + b[1][2] + sizeof(a) + sizeof(b) + sizeof(row);
  }
  return r;
}

static int clauses(int n) {
  int a[n], b[n], last[n], own[n], r = 0;
  for (int i = 0; i < n; i++)
    a[i] = b[i] = i;
#pragma omp parallel num_threads(2) firstprivate(a) private(own) reduction(+ : r)
  {
    for (int i = 0; i < n; i++)
      own[i] = a[i]++;
    r += own[n - 1] + a[0];
  }
#pragma omp parallel for num_threads(2) firstprivate(b) lastprivate(last)
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++)
      last[j] = i * b[j];
  for (int i = 0; i < n; i++)
    r += a[i] + 10 * last[i];
  return r;
}

static int parameters(int n, int m, struct point points[n][m],
                      const int (*weights)[n + 1], int plain[static n]) {
  int r = 0;
#pragma omp parallel for num_threads(2) collapse(2) reduction(+ : r)
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      r += points[i][j].x * points[i][j].y + weights[1][i] + plain[i];
  points++;
#pragma omp parallel num_threads(2)
#pragma omp single
  r += points[0][1].x + sizeof(*weights);
  return r;
}

// The second bound changes the variable of the first one.
static int changed_bounds(int n, int a[][n], int b[][n++]) {
  int sizes = sizeof(*a) / sizeof(int);
#pragma omp parallel num_threads(2) shared(a, b)
#pragma omp single
  {
    a[1][0] = 10 * b[1][1];
    sizes += sizeof(*b) / sizeof(int);
  }
  return 10000 * a[1][0] + 100 * sizes + n;
}

// Loops that are the body of another statement, or that a goto repeats
static int in_bodies(int n) {
  int r = 0;
  while (n < 4)
    for (int a[n], i = 0; i < 1; i++) {
#pragma omp parallel num_threads(2) shared(a)
#pragma omp single
      a[i] = sizeof(a) + i;
      r = 100 * r + a[0];
      n++;
    }
#pragma omp parallel num_threads(2)
  for (int b[n + 1], i = 0; i < 1; i++)
#pragma omp single
    r += sizeof(b);
  for (int i = (n = 1), c[n], j = n++, d[n]; i < 3; i++)
    r += i * sizeof(c) + sizeof(d) + j;
again:
  for (int e[n];;) {
    r = 10 * r + sizeof(e);
    if (n++ < 4)
      goto again;
    break;
  }
  return r;
}

// Bounds of types that are written in expressions are evaluated there.
static int change(int *n, int value) { return *n = value; }
static int in_expressions(int n, const int *data, int zero) {
  typedef int row[n];
  int r = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    int m = n, i = 0;
    r = sizeof(row);
    r += change(&m, sizeof(int[m]));
    r = 10 * r + (change(&m, 5), sizeof(int[m]));
    r = 10 * r + (zero ? sizeof(char[10 / zero]) : m);
    r = 10 * r + (zero && sizeof(char[10 % zero]) != 0);
    while (i < (int)sizeof(char[m])) {
      r += i++;
      m -= i % 2;
    }
    for (i = sizeof(char[m]); i < (int)sizeof(char[m][n]); i++)
      r++;
    r = 10 * r + (int)sizeof(char[m++]) + m;
    if (sizeof(char[m]) > 2)
      r += sizeof *(m = n, (const int(*)[m])data);
    r = 10 * r + (zero ? *(const int (*)[m])data : *(const int (*)[n])data)[1];
    r = 10 * r + ((const int(*)[2][m])data)[0][1][m - 1];
  }
  return r;
}

static int in_regions(int n, const int *data) {
  int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
  {
    int own[n];
    const int(*matrix)[n] = (const int(*)[n])data;
    for (int i = 0; i < n; i++)
      own[i] = matrix[1][i];
#pragma omp parallel num_threads(2) shared(own) reduction(+ : r)
    r += own[n - 1] + sizeof(own);
    if (n > 2)
      r += sizeof(int[n][n + 1]) + ((const int(*)[n])data)[1][0];
  }
  return r;
}

static int walk(int n, int depth, const int values[n]) {
  int next_values[n], r = 0, left, right;
  for (int i = 0; i < n; i++)
    next_values[i] = values[i] + 1;
  if (depth == 0) {
    for (int i = 0; i < n; i++)
      r += next_values[i];
    return r;
  }
#pragma omp task shared(left, next_values) firstprivate(n)
  left = walk(n - 1, depth - 1, next_values);
#pragma omp task shared(right, next_values) depend(out : next_values[0])
  right = walk((int)(sizeof(next_values) / sizeof(next_values[0])) - 1,
               depth - 1, next_values + 1);
#pragma omp taskwait
  return left + right;
}

static int in_loops(int n) {
  int r = 0;
  for (int k = 1; k < 4; k++) {
    int a[n * k];
    int(*whole)[n * k] = &a;
#pragma omp parallel for num_threads(2)
    for (int i = 0; i < n * k; i++)
      a[i] = i + k;
#pragma omp parallel num_threads(2) reduction(+ : r)
    r += (*whole)[n * k - 1] + sizeof(*whole);
  }
  return r;
}

// A local array whose bound looks like the one of a parameter, but has another
// value
static int similar_bounds(int n, int a[][n], int b[][a[0][0]]) {
  ++a;
  int c[a[0][0]], sum = 0;
  int d[2][a[0][0]];
#pragma omp parallel for num_threads(2) reduction(+ : sum)
  for (int i = 0; i < a[0][0]; i++) {
    c[i] = i;
    d[1][i] = b[1][0] + i;
    sum += c[i] + d[1][i];
  }
  return sum * 1000 + sizeof(c) * 10 + sizeof(d[0]) + sizeof(b[0]) * 100;
}

// The bounds of local arrays can use a parameter after it has changed.
static int bounds_from_parameters(int n, int a[][n]) {
  ++a;
  int b[a[0][0]], r = 0;
  typedef int row[a[0][1]];
  row c;
#pragma omp parallel num_threads(2) reduction(+ : r) shared(b, c)
  r += (int)(sizeof(b) + sizeof(c) + sizeof(int[a[0][0] + 1])) * a[-1][1];
  return r;
}

// Nothing may read a pointer only for the bounds of its type.
static int pointers_to_arrays(int n, int (*volatile *p)[n], int (*q[2])[n]) {
  int r = p == 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
  r += p != 0 ? (**p)[1] + (*q[1])[0] + (int)sizeof(**p) : n;
  return r;
}

// Names of the program that look like the ones of generated variables
int numbers__bound1 = 3;
enum { others__bound2 = 4 };

void similar_names(int n) {
  int numbers[numbers__bound1], others[others__bound2 + n];
#pragma omp parallel for num_threads(2) shared(numbers, others)
  for (int i = 0; i < 3; i++) {
    numbers[i] = numbers__bound1 + i + (int)sizeof(numbers);
    others[i] = others__bound2 + (int)sizeof(others);
  }
  printf("similar names %d %d %d\n", numbers[0], numbers[2], others[1]);
  {
    typedef int first__bound1;
    struct second__bound1;
    int first[n], second[n];
#pragma omp parallel for num_threads(2) shared(first, second)
    for (int i = 0; i < 5; i++)
      first[i] = second[i] = i + (int)sizeof(first);
    printf("similar names %d %d\n", first[2], second[4]);
  }
}

int main(void) {
  int n = 2;
  struct point points[n][3];
  int weights[2][n + 1], plain[n], data[9];
#pragma omp parallel for num_threads(2)
  for (int i = 0; i < n; i++) {
    plain[i] = i;
    for (int j = 0; j < 3; j++) {
      points[i][j].x = i + 1;
      points[i][j].y = j;
      weights[i][j] = i + j;
    }
  }
  for (int i = 0; i < 9; i++)
    data[i] = i;
  int r = 0;
#pragma omp parallel num_threads(3)
#pragma omp single
  r = walk(6, 3, data);
  printf("%d %d\n", shared_arrays(3), calls);
  printf("%d %d\n", named_types(3), clauses(4));
  printf("%d\n", parameters(n, 3, points, (const int(*)[n + 1])weights, plain));
  printf("%d %d %d\n", in_regions(3, data), r, in_loops(2));
  int rows[2][3] = {{0, 1, 2}, {3, 4, 5}};
  printf("%d %d %d\n", changed_bounds(3, rows, rows), in_bodies(1),
         in_expressions(3, data, 0));
  int(*volatile first)[3] = rows, (*all[2])[3] = {rows, rows + 1};
  printf("%d %d %d\n", bounds_from_parameters(3, rows),
         pointers_to_arrays(3, 0, 0), pointers_to_arrays(3, &first, all));
  similar_names(5);
  int sizes[2][2] = {{2, 0}, {5, 0}}, items[2][2] = {{1, 2}, {3, 4}};
  printf("%d\n", similar_bounds(2, sizes, items));
  return 0;
}
