// Members of objects and pointers in map clauses.
#include <stdio.h>
#include <stdlib.h>

struct inner {
  double z[3];
  int *q;
};
struct outer {
  int x;
  double y;
  int *p;
  int a[8];
  struct inner i;
  struct outer *next;
};
struct flexible {
  int n;
  double d[];
};
struct unnamed_parts {
  int k;
  struct {
    int a;
    int *b;
  };
  union {
    int u;
    float f;
  };
};
typedef struct {
  int n;
  float *v;
} vec;
typedef struct grid {
  int nx, ny;
  double **rows;
  double *flat;
  const char *name;
} grid_t;

static int sum(const int *p, int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s = s * 3 + p[i];
  return s;
}

void object_members(void) {
  int n = 6;
  struct outer v = {1, 2.5, malloc(6 * sizeof(int)), {1, 2, 3, 4, 5, 6, 7, 8}};
  v.i.q = malloc(6 * sizeof(int));
  v.i.z[0] = 1, v.i.z[1] = 2, v.i.z[2] = 3;
  struct outer w = v, *pv = &v, *pw = &w;
  w.p = malloc(6 * sizeof(int));
  w.next = &v;
  for (int i = 0; i < n; i++) {
    v.p[i] = i;
    w.p[i] = 2 * i;
    v.i.q[i] = i * i;
  }
#pragma omp target map(tofrom : v.x)
  v.x += 5;
  // Several members, the first member of the object is none of them.
#pragma omp target map(tofrom : v.y, v.a[2 : 3])
  {
    v.y += v.a[2];
    v.a[4] = 9;
  }
  printf("members %d %g %d\n", v.x, v.y, sum(v.a, 8));
  // The kernel uses members that the clause does not have.
#pragma omp target map(tofrom : v.p[0 : n])
  {
    v.p[1] += v.x + v.a[1];
    v.x = 5;
  }
  printf("pointer %d %d\n", sum(v.p, n), v.x);
#pragma omp target teams distribute parallel for map(tofrom : v.i.q[0 : n])    \
    map(to : v.i.z)
  for (int i = 0; i < n; i++)
    v.i.q[i] += (int)v.i.z[i % 3];
  printf("nested %d\n", sum(v.i.q, n));
#pragma omp target map(tofrom : pv->p[1 : 3], pv->y) map(to : pv->x)
  {
    pv->p[2] = pv->x;
    pv->y = pv->p[1];
  }
  printf("arrow %d %g\n", sum(v.p, n), v.y);
#pragma omp target map(tofrom : v) map(tofrom : v.p[0 : n], v.i.q[0 : 2])
  {
    v.x++;
    v.p[0] = v.i.q[1];
    v.i.q[0] = v.p[5];
  }
  printf("object %d %d %d\n", v.x, sum(v.p, n), sum(v.i.q, n));
#pragma omp target data map(tofrom : pw[0 : 1])
  {
#pragma omp target data map(tofrom : pw->next[0 : 1], pw->p[0 : n])
    {
#pragma omp target map(tofrom : pw->next->p[0 : n])
      {
        pw->next->p[3] = pw->p[2];
        pw->next->x = 77;
        pw->x = 78;
      }
    }
  }
  printf("chain %d %d %d\n", v.x, w.x, sum(v.p, n));
#pragma omp target enter data map(to : v.p[0 : n], v.x)
  v.p[1] = 200;
#pragma omp target update to(v.p[1 : 1])
#pragma omp target map(v.p[0 : n])
  v.p[3] = v.p[1];
#pragma omp target exit data map(from : v.p[0 : n], v.x)
  printf("update %d\n", v.p[3]);
  free(v.p);
  free(v.i.q);
  free(w.p);
}

void other_objects(void) {
  struct flexible *f = malloc(sizeof *f + 5 * sizeof(double));
  f->n = 5;
  for (int i = 0; i < 5; i++)
    f->d[i] = i;
#pragma omp target teams distribute parallel for map(to : f->n)                \
    map(tofrom : f->d[0 : 5])
  for (int i = 0; i < f->n; i++)
    f->d[i] *= f->n;
  printf("flexible %g %g\n", f->d[4], f->d[1]);
  struct unnamed_parts v = {1, {2, malloc(4 * sizeof(int))}, {3}};
  for (int i = 0; i < 4; i++)
    v.b[i] = i;
#pragma omp target map(tofrom : v.a, v.b[0 : 4])
  {
    v.b[2] = v.a;
    v.a = 7;
  }
  printf("unnamed %d %d\n", v.b[2], v.a);
  free(v.b);
  free(f);
}

void arrays_of_objects(void) {
  vec t[3], *p = t;
  for (int k = 0; k < 3; k++) {
    t[k].n = 4;
    t[k].v = calloc(4, sizeof(float));
  }
#pragma omp target enter data map(to : t)
  for (int k = 0; k < 3; k++) {
#pragma omp target enter data map(to : t[k].v[0 : t[k].n])
  }
#pragma omp target teams distribute parallel for collapse(2)
  for (int k = 0; k < 3; k++)
    for (int i = 0; i < 4; i++)
      t[k].v[i] += k * 10 + i;
  for (int k = 0; k < 3; k++) {
#pragma omp target exit data map(from : t[k].v[0 : t[k].n])
  }
#pragma omp target exit data map(release : t)
  printf("array %g %g\n", t[2].v[3], t[1].v[0]);
#pragma omp target map(tofrom : t[1].v[0 : 4])
  t[1].v[2] = t[1].n;
#pragma omp target map(tofrom : p[2].v[1 : 3], p[2].n)
  {
    p[2].v[1] = -1;
    p[2].n = 2;
  }
  printf("array %g %g %d\n", t[1].v[2], t[2].v[1], t[2].n);
  for (int k = 0; k < 3; k++)
    free(t[k].v);
}

static void scale(grid_t *g, double by) {
#pragma omp target teams distribute parallel for collapse(2)                   \
    map(to : g->nx, g->ny) map(tofrom : g->flat[0 : g->nx * g->ny])
  for (int i = 0; i < g->nx; i++)
    for (int j = 0; j < g->ny; j++)
      g->flat[i * g->ny + j] *= by;
}

void pointers_to_pointers(void) {
  grid_t g = {3, 4, malloc(3 * sizeof(double *)), malloc(12 * sizeof(double)),
              "grid"};
  for (int i = 0; i < 3; i++)
    g.rows[i] = calloc(4, sizeof(double));
  for (int i = 0; i < 12; i++)
    g.flat[i] = i;
  scale(&g, 2);
  printf("grid %g\n", g.flat[11]);
#pragma omp target data map(to : g) map(tofrom : g.flat[0 : 12])
  {
    scale(&g, 0.5);
#pragma omp target enter data map(to : g.rows[0 : 3])
    for (int i = 0; i < 3; i++) {
#pragma omp target enter data map(to : g.rows[i][0 : 4])
    }
#pragma omp target
    for (int i = 0; i < 3; i++)
      g.rows[i][i] = -i;
#pragma omp target exit data map(release : g.rows[0 : 3])
    for (int i = 0; i < 3; i++) {
#pragma omp target exit data map(from : g.rows[i][0 : 4])
    }
  }
  double s = 0, *line[2] = {g.flat, g.flat + 4};
  for (int i = 0; i < 12; i++)
    s = s * 1.5 + g.flat[i] + g.rows[i / 4][i % 4];
#pragma omp target map(tofrom : line[1][0 : 4])
  line[1][3] = 42;
  printf("rows %g %g\n", s, g.flat[7]);
  grid_t *many = malloc(2 * sizeof *many);
  many[0] = many[1] = g;
#pragma omp target map(tofrom : many[1].flat[0 : 2], many[1].nx)               \
    map(to : many[1].ny)
  {
    many[1].flat[1] = many[1].ny;
    many[1].nx = 1;
  }
#pragma omp target map(tofrom : (*many).flat[2 : 1])
  (*many).flat[2] = 5;
#pragma omp target map(tofrom : *many)
  many->ny = 6;
  printf("many %g %d %g %d\n", g.flat[1], many[1].nx, g.flat[2], many->ny);
  free(many);
  for (int i = 0; i < 3; i++)
    free(g.rows[i]);
  free(g.rows);
  free(g.flat);
}

int main(void) {
  object_members();
  other_objects();
  arrays_of_objects();
  pointers_to_pointers();
  return 0;
}
