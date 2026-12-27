// The threads of a target region share the variables that are private to it
#include <omp.h>
#include <stdio.h>

int calls = 5;

static int nested(int count) {
  int result = 0;
#pragma omp target firstprivate(count) map(from : result)
#pragma omp parallel shared(count) num_threads(4)
  {
#pragma omp atomic
    count++;
#pragma omp barrier
    if (omp_get_thread_num() == 0)
      result = count;
  }
  return result * 100 + count;
}

// A clause for a variable comes before the default. Clang 23 changes no
// variable here, but no thread can have a copy.
static int has_copies(int count) {
  int result = 0, own = 1;
#pragma omp target firstprivate(count, own) map(from : result)
#pragma omp parallel default(private) shared(count, result) num_threads(4)
  {
    own = 2;
#pragma omp atomic
    count += own;
#pragma omp barrier
    if (omp_get_thread_num() == 0)
      result = count;
  }
  return result == 2 || own != 1;
}

static int implicit(int count, int threads) {
  int result = 0;
#pragma omp target map(from : result) if (threads > 2)
  {
#pragma omp parallel num_threads(threads)
    {
#pragma omp atomic
      count += 2;
#pragma omp atomic
      calls++;
#pragma omp barrier
      if (omp_get_thread_num() == 0)
        result = count * 10 + calls;
    }
  }
  return result * 100 + count;
}

static int teams(int count, int step) {
  int result = 0;
#pragma omp target map(tofrom : result) firstprivate(count)
#pragma omp teams num_teams(2) shared(count)
  {
    int now;
#pragma omp atomic capture
    now = count += step;
#pragma omp atomic
    result += now;
  }
  return result * 100 + count;
}

// Only the copies of the threads change here.
static int separate(int count) {
  int result = 0, i;
#pragma omp target
#pragma omp parallel for firstprivate(count) reduction(+ : result)
  for (i = 0; i < 8; i++) {
    count = i * 2;
    result += count;
  }
  return result * 100 + count;
}

// The teams share the variable, but the result belongs to the loop.
static int both(int count, int total) {
  int result = 0;
#pragma omp target map(tofrom : total)
#pragma omp teams num_teams(1)
#pragma omp distribute parallel for reduction(+ : total) num_threads(4)
  for (int i = 0; i < 8; i++) {
#pragma omp atomic
    count += i;
    total += 2;
  }
  return total * 100 + count;
}

// Only the index of a loop with a directive is private.
static int serial_loop(int x) {
  int result = 0;
#pragma omp target firstprivate(x) map(tofrom : result)
#pragma omp parallel num_threads(4) shared(x)
  {
    if (omp_get_thread_num() == 0)
      for (x = 0; x < 4; ++x)
        ;
#pragma omp barrier
#pragma omp atomic
    result += x;
  }
  return result;
}

static int arrays(int count) {
  int first[2][2] = {{1, 2}, {3, 4}}, bounded[count], sums[4], unset,
      scratch[4];
  for (int i = 0; i < count; i++)
    bounded[i] = i;
#pragma omp target firstprivate(first, bounded) private(unset, scratch)        \
    map(from : sums)
#pragma omp parallel num_threads(4)
  {
    int me = omp_get_thread_num();
    if (me == 1)
      unset = 100;
    first[me / 2][me % 2] *= 2;
    bounded[me] += 10;
    scratch[me] = me;
#pragma omp barrier
    sums[me] = first[0][0] + first[1][1] + bounded[0] + bounded[3] + unset +
               scratch[3 - me];
  }
  return sums[0] * 1000 + sums[3] + first[1][1] + bounded[1];
}

static int results_of_loops(int count) {
  int last[4] = {5, 6, 7, 8}, scalar = 3;
#pragma omp target firstprivate(last)
#pragma omp parallel for lastprivate(last)
  for (int i = 0; i < count; i++)
    last[i % 4] = i;
#pragma omp target firstprivate(scalar) defaultmap(tofrom : scalar)
#pragma omp parallel for lastprivate(scalar)
  for (int i = 0; i < count; i++)
    scalar = i;
  return last[0] * 10 + scalar;
}

// The loop changes its own copy of a lastprivate variable.
static int results_of_simd(int count) {
  int x = 7, seen[4], pair[2] = {5, 6};
#pragma omp target map(from : seen) map(tofrom : x, pair)
  {
    int *original = &x;
#pragma omp simd lastprivate(x)
    for (int i = 0; i < 4; i++) {
      x = i;
      seen[i] = *original;
    }
#pragma omp simd collapse(2) lastprivate(pair)
    for (int i = 0; i < count; i++)
      for (int j = 0; j < 2; j++)
        pair[0] = pair[1] = i + j;
  }
  return (seen[0] * 10 + seen[3]) * 1000 + x * 100 + pair[0] * 10 + pair[1];
}

// A loop has its own copies of a mapped array and a mapped pointer.
static int copies_of_mapped(int count) {
  int a[2] = {1, 2}, sums[3] = {0, 0, 0}, *p = a;
#pragma omp target parallel num_threads(2) map(tofrom : a, sums) map(p[0 : 2])
  {
#pragma omp for firstprivate(a)
    for (int i = 0; i < count; i++) {
      a[1]++;
#pragma omp atomic
      sums[0] += a[1] > 2;
    }
#pragma omp for private(a, p)
    for (int i = 0; i < count; i++) {
      p = a;
      p[0] = 9;
#pragma omp atomic
      sums[1] += a[0];
    }
#pragma omp atomic
    sums[2] += p[0] + a[1];
  }
  return ((sums[0] * 100 + sums[1]) * 10 + sums[2]) * 100 + a[0] * 10 + a[1];
}

int main(void) {
  printf("%d %d %d %d\n", nested(0), has_copies(0), implicit(1, 3),
         implicit(1, 1));
  printf("%d %d %d %d\n", teams(3, 6), separate(9), both(1, 5), calls);
  printf("%d %d %d\n", serial_loop(9), arrays(5), results_of_loops(8));
  printf("%d %d %d\n", results_of_simd(3), results_of_simd(0),
         copies_of_mapped(4));
  return 0;
}
