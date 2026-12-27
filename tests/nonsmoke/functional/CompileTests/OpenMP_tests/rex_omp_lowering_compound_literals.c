// Compound literals in the statements of regions
#include <stdio.h>

struct point {
  int x, y;
};
struct line {
  struct point from, to;
  const char *name;
};

static int use(const struct point *p) { return p->x * 10 + p->y; }

static int length(const struct line *l) {
  return l->to.x - l->from.y + l->name[0];
}

static void single_statements(int n) {
  struct point p[4] = {{0}};
  int r = 0;
#pragma omp parallel num_threads(1)
  p[0] = (struct point){1, n};
#pragma omp parallel for num_threads(2)
  for (int i = 1; i < 4; i++)
    p[i] = (struct point){i, n};
#pragma omp parallel num_threads(2) reduction(+ : r)
  r += use(&(struct point){n, n});
#pragma omp parallel num_threads(2)
#pragma omp single
  for (int *q = (int[]){1, 2, n, 0}; *q; q++)
    r += *q;
  printf("statements %d %d %d %d\n", use(&p[0]), use(&p[1]), use(&p[3]), r);
}

static void blocks(int n) {
  struct point p[4] = {{0}};
  int r = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    r = length(&(struct line){(struct point){1, n}, {n, 2}, "a"});
    r += length(&(struct line){.to = (struct point){.x = n},
                               .name = (const char[]){(char)n, 0}});
  }
#pragma omp parallel num_threads(2) reduction(+ : r)
  {
#pragma omp for
    for (int i = 0; i < 4; i++) {
      struct point *q = &(struct point){i, n};
      if (i & 1)
        p[i] = (struct point){q->x, n};
      else
        r += use(&(struct point){.y = i, .x = q->y});
      for (int j = 0; j < 2; j++)
        r += ((const int[]){1, 2, 3})[j];
    }
    r += sizeof((char[]){"abc"});
  }
  printf("blocks %d %d %d\n", use(&p[1]), use(&p[3]), r);
}

static void tasks_and_sections(int n) {
  struct point p[4] = {{0}};
  int r = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
#pragma omp task shared(p) firstprivate(n)
    p[0] = (struct point){1, n};
#pragma omp task shared(p)
    {
      p[1] = (struct point){.x = n, .y = 1};
    }
#pragma omp task shared(r)
    r = ((int[]){1, 2, n})[2];
#pragma omp taskwait
  }
#pragma omp parallel sections num_threads(2)
  {
#pragma omp section
    p[2] = (struct point){2, n};
#pragma omp section
    {
      p[3] = (struct point){3, n};
    }
  }
  printf("tasks %d %d %d %d %d\n", use(&p[0]), use(&p[1]), use(&p[2]),
         use(&p[3]), r);
}

static void nested_statements(int n) {
  struct point p[4] = {{0}};
  int r = 0;
#pragma omp parallel for num_threads(2)
  for (int i = 0; i < 4; i++)
    switch (i) {
    case 0:
      p[0] = (struct point){4, n};
      break;
    case 1:
      do
        p[1] = (struct point){p[1].x + 1, n};
      while (p[1].x < (struct point){n, 1}.x);
      break;
    default:
      while (p[i].x < i)
        p[i] = (struct point){p[i].x + 1, 1};
    }
#pragma omp parallel num_threads(2)
#pragma omp single
  if (use(&(struct point){n, 1}) > n)
    r += 5;
  else
    r = (struct point){1, 2}.y;
  printf("nested %d %d %d %d %d\n", use(&p[0]), use(&p[1]), use(&p[2]),
         use(&p[3]), r);
}

int main(void) {
  single_statements(3);
  blocks(4);
  tasks_and_sections(5);
  nested_statements(6);
  return 0;
}
