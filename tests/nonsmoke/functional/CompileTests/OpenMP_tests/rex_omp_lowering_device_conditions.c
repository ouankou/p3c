// Target regions with a condition run on the host if it is false.
#include <omp.h>
#include <stdio.h>

void constructs(void) {
  int n = 40, a[40], s, last = -1, c = 3, iterations = 0, *p = a;
  for (int i = 0; i < n; i++)
    a[i] = i;
  for (int on = 0; on < 2; on++) {
    s = 0;
    int host = 9;
#pragma omp target teams distribute parallel for if (on) map(tofrom : a, last) \
    reduction(+ : s) lastprivate(last) collapse(2)
    for (int i = 0; i < 8; i++)
      for (int j = 0; j < 5; j++) {
        a[i * 5 + j] += c;
        s += a[i * 5 + j];
        last = i * j;
      }
    printf("loop %d %d\n", s, last);
#pragma omp target if (target : on == 1) map(tofrom : a[0 : 4])                \
    defaultmap(tofrom : scalar)
    {
      c++;
      host = omp_is_initial_device();
      a[1] = c;
    }
    printf("region %d %d %d\n", c, host == 1 || on, a[1]);
#pragma omp target if (on) map(tofrom : p[0 : n])
    {
      c++;
      for (int i = 0; i < n; i++)
        p[i] += c;
    }
    printf("private scalar %d %d\n", c, a[39]);
#pragma omp target parallel num_threads(4) if (target : on)                    \
    if (parallel : !on) map(tofrom : iterations)
    {
#pragma omp for
      for (int i = 0; i < 10; i++) {
#pragma omp atomic
        iterations++;
      }
    }
#pragma omp target teams distribute if (on)
    for (int i = 0; i < n; i++)
      a[i] *= 2;
  }
  long r = 0;
  for (int i = 0; i < n; i++)
    r = (r * 7 + a[i]) % 10007;
  printf("result %ld %d\n", r, iterations);
}

void region_of_loops(int on, int *a, int n) {
  int x = 2;
#pragma omp parallel num_threads(3)
#pragma omp single
#pragma omp target parallel if (target : on) num_threads(4)                    \
    map(tofrom : a[0 : n], x)
  {
    int mine = x;
#pragma omp barrier
#pragma omp for
    for (int i = 0; i < n; i++)
      a[i] += mine;
#pragma omp for
    for (int i = 0; i < 5; i++) {
#pragma omp atomic
      x += 1;
    }
#pragma omp for schedule(static) nowait
    for (int i = 0; i < n; i++)
      a[i] *= 2;
  }
  printf("loops %d\n", x);
}

struct pair {
  int first;
  double second;
};

// The host has its own copies of these variables, too.
void aggregates(void) {
  struct pair p = {1, 2.5};
  int a[3] = {1, 2, 3}, r = 0;
  for (int on = 0; on < 2; on++) {
#pragma omp target if (on) defaultmap(firstprivate : aggregate) map(tofrom : r)
    {
      p.first += 4;
      a[1] = p.first + 5;
      r += a[1] + a[2];
    }
  }
  printf("copies %d %d %d\n", p.first, a[1], r);
#pragma omp target if (r < 0)
  {
    p.first = 8;
    a[1]++;
  }
  printf("shared %d %d\n", p.first, a[1]);
}

// The loop of the host copies the value from outside of the parallel region.
void private_by_default(int on) {
  int x = 7, y = 1, a[6];
#pragma omp target parallel for if (target : on) default(private)              \
    firstprivate(x) lastprivate(y) shared(a) map(from : a) map(tofrom : y)
  for (int i = 0; i < 6; i++) {
    x += i;
    y = x - i;
    a[i] = y;
    x -= i;
  }
  printf("default %d %d %d %d\n", x, y, a[0], a[5]);
}

// Only a parallel construct adds a level of threads.
void levels(int on) {
  int plain = 9, teams = 9, loop = 9, parallel = 9, threads = 0, sum = 1;
#pragma omp target if (target : on) map(tofrom : plain)
  plain = on ? 0 : omp_get_level() + omp_get_thread_num();
#pragma omp target teams if (on) map(tofrom : teams) reduction(+ : sum)
  {
    teams = on ? 0 : omp_get_level();
    sum += 4;
  }
#pragma omp target teams distribute if (on) map(tofrom : loop)
  for (int i = 0; i < 3; i++)
    loop = on ? 0 : omp_get_level();
#pragma omp target parallel if (on) map(tofrom : parallel) num_threads(1)
  parallel = on ? 1 : omp_get_level();
  printf("levels %d %d %d %d %d\n", plain, teams, loop, parallel, sum > 4);
#pragma omp parallel num_threads(3) shared(threads)
#pragma omp critical
#pragma omp target if (on) map(tofrom : threads)
  threads += 2;
  printf("threads %d\n", threads);
}

int main(void) {
  levels(0);
  levels(1);
  int a[20];
  unsigned s = 0;
  constructs();
  aggregates();
  private_by_default(0);
  private_by_default(1);
  for (int i = 0; i < 20; i++)
    a[i] = i;
  region_of_loops(1, a, 20);
  region_of_loops(0, a, 20);
  for (int i = 0; i < 20; i++)
    s = s * 3 + a[i];
  printf("loops %u\n", s);
  return 0;
}
