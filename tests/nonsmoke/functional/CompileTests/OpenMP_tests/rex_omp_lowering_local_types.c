// An outlined region can use every type that the function around it declares.
#include <stdio.h>

static int tag(void) {
  // This comment stays in the function.
  struct S {
    int a;
    struct S *next;
  } s = {1, 0}, *p = &s;
  int sum = 0;
#pragma omp parallel for reduction(+ : sum) shared(p)
  for (int i = 0; i < 10; i++) {
    struct S copy = *p;
    sum += copy.a;
  }
  return sum;
}

// The same names as in the function before.
static int aliases(void) {
  struct S {
    double d[3];
  };
  typedef struct {
    struct S s;
    int n;
  } T, *P;
  enum kind { none, some = 5 } kind = none;
  enum { size = 3 };
  T t = {{{1, 2, 3}}, 0};
  P q = &t;
#pragma omp parallel shared(t, kind) num_threads(2)
  {
#pragma omp single
    {
      for (int i = 0; i < size; i++)
        t.n += (int)t.s.d[i];
      kind = some;
    }
  }
  return q->n + kind;
}

static int unnamed(void) {
  struct {
    int a;
  } s = {1};
  enum { first = 1, second } e = first;
  union {
    int i;
    unsigned u;
  } values[2] = {{1}, {2}};
#pragma omp parallel shared(s, e, values) num_threads(2)
#pragma omp single
  {
    s.a += values[1].i;
    e = second;
  }
  return s.a * 10 + e;
}

// The declarations ahead of a definition move along.
static int declared_ahead(void) {
  struct S;
  struct S {
    int a;
  };
  struct N;
  struct T {
    struct N *next;
    struct S s;
  };
  struct N {
    struct T t;
    int k;
  };
  typedef int number;
  typedef int number;
  struct S s = {3};
  struct N n = {{0, {4}}, 5};
  number extra = 1;
  n.t.next = &n;
#pragma omp parallel shared(s, n, extra) num_threads(2)
#pragma omp single
  {
    struct S copy = s;
    number more = extra;
    s.a += copy.a + n.t.next->k + more;
  }
  struct S result = s;
  return result.a;
}

static int nested(void) {
  struct S {
    struct T {
      int a;
    } t;
    enum E { one = 1, two } e;
    union {
      int x;
      float y;
    };
    struct {
      int z;
    } w;
  } s = {{1}, two, {3}, {4}};
  struct T other = {5};
  enum E e = one;
#pragma omp parallel shared(s, other, e) num_threads(2)
#pragma omp single
  {
    struct T copy = s.t;
    s.t.a = copy.a + other.a;
    s.e = one;
    s.x += e;
    s.w.z += two;
  }
  return s.t.a * 1000 + s.e * 100 + s.x * 10 + s.w.z;
}

// Values and bounds that other local enumerators give.
static int constants(void) {
  enum { n = 4 };
  enum { m = n + 1, last = m - 1 };
  struct S {
    int data[m];
    int bits : n;
  } s = {{0}, 0};
#pragma omp parallel shared(s) num_threads(2)
#pragma omp single
  s.data[last] = m;
  return s.data[4];
}

static int in_region(void) {
  int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
    struct inner {
      int v;
    } x = {1};
    typedef struct inner alias;
#pragma omp parallel num_threads(2) reduction(+ : total) firstprivate(x)
    {
      alias y = x;
      total += y.v;
    }
  }
  return total > 0;
}

enum { p = 1, q } global;

static int typedefs_in_region(void) {
  int result = 0;
#pragma omp parallel shared(result) num_threads(2)
#pragma omp single
  {
    typedef struct {
      int n;
    } T, *P;
    typedef enum { zero, one } E;
    T t = {4};
    P p = &t;
    E e = one;
    result = p->n + e;
  }
  return result;
}

int main(void) {
#pragma omp parallel shared(global)
  {
#pragma omp single
    global = q;
  }
  printf("%d %d %d\n", tag(), aliases(), unnamed());
  printf("%d %d %d %d\n", nested(), constants(), in_region(), (int)global);
  printf("%d %d\n", declared_ahead(), typedefs_in_region());
  return 0;
}
