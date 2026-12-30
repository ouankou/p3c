// Loops over unsigned numbers can go beyond the largest signed one.
#include <limits.h>
#include <omp.h>
#include <stdio.h>

#define MIDDLE 9223372036854775808ull

typedef unsigned long long number;

static void worksharing(number first, number last) {
  number count = 0, bits = 0;
#pragma omp parallel for num_threads(3) reduction(+ : count) reduction(^ : bits)
  for (number i = first; i < last; ++i) {
    ++count;
    bits ^= i * 3;
  }
#pragma omp parallel for num_threads(3) schedule(static, 3)                    \
    reduction(+ : count) reduction(^ : bits)
  for (number i = first; i < last; i += 2) {
    ++count;
    bits ^= i * 5;
  }
#pragma omp parallel for num_threads(3) schedule(dynamic, 2)                   \
    reduction(+ : count) reduction(^ : bits)
  for (number i = last; i > first; --i) {
    ++count;
    bits ^= i * 7;
  }
#pragma omp parallel for num_threads(3) schedule(guided) collapse(2)           \
    reduction(+ : count) reduction(^ : bits)
  for (number i = first; i <= last; i += 3)
    for (unsigned k = UINT_MAX - 4; k < UINT_MAX; ++k) {
      ++count;
      bits ^= i * 9 + k;
    }
  printf("worksharing %llu %llu\n", count, bits);
}

// A thread that skips the chunks of the others must not leave the range of the
// type.
static void chunks(number n, int limit, long long far) {
  number count = 0, bits = 0;
#pragma omp parallel for num_threads(3) schedule(static, 4)                    \
    reduction(+ : count) reduction(^ : bits)
  for (number i = n; i > 0; --i) {
    ++count;
    bits ^= i * 3;
  }
#pragma omp parallel for num_threads(3) schedule(static, 2)                    \
    reduction(+ : count) reduction(^ : bits)
  for (number i = ULLONG_MAX - n; i < ULLONG_MAX; ++i) {
    ++count;
    bits ^= i * 5;
  }
#pragma omp parallel for num_threads(3) schedule(static, 5)                    \
    reduction(+ : count) reduction(^ : bits)
  for (int i = limit - 20; i < limit; i += 3) {
    ++count;
    bits ^= (number)i * 7;
  }
#pragma omp parallel for num_threads(3) schedule(static, 1)                    \
    reduction(+ : count) reduction(^ : bits)
  for (long long i = far; i > -far; i -= far / 4) {
    ++count;
    bits ^= (number)i * 9;
  }
#pragma omp parallel for num_threads(3) schedule(static, 2)                    \
    reduction(+ : count) reduction(^ : bits)
  for (long long i = LLONG_MAX - 22; i < LLONG_MAX - 2; i += 3) {
    ++count;
    bits ^= (number)i * 13;
  }
#pragma omp teams num_teams(3) reduction(+ : count) reduction(^ : bits)
#pragma omp distribute parallel for num_threads(2) dist_schedule(static, 7)    \
    schedule(static, 2) reduction(+ : count) reduction(^ : bits)
  for (number i = 2 * n; i > n / 2; i -= 2) {
    ++count;
    bits ^= i * 11;
  }
  printf("chunks %llu %llu\n", count, bits);
}

static void ordered(number first, number last) {
  number value = 1, latest = 0;
#pragma omp parallel for num_threads(3) ordered schedule(dynamic)              \
    lastprivate(latest)
  for (number i = first; i < last; ++i) {
#pragma omp ordered
    value = value * 31 + i;
    latest = i;
  }
#pragma omp parallel for num_threads(3) ordered(1)
  for (number i = first; i < last; ++i) {
#pragma omp ordered depend(sink : i - 1)
    value = value * 17 + i;
#pragma omp ordered depend(source)
  }
  printf("ordered %llu %llu\n", value, latest);
}

static void teams_and_tasks(number first, number last) {
  number count = 0, bits = 0;
#pragma omp teams num_teams(2) reduction(+ : count) reduction(^ : bits)
#pragma omp distribute parallel for num_threads(2) reduction(+ : count)        \
    reduction(^ : bits)
  for (number i = first; i < last; ++i) {
    ++count;
    bits ^= i * 11;
  }
#pragma omp parallel num_threads(3)
#pragma omp single
#pragma omp taskloop reduction(+ : count) reduction(^ : bits)
  for (number i = last; i > first; i -= 2) {
    ++count;
    bits ^= i * 13;
  }
  printf("teams and tasks %llu %llu\n", count, bits);
}

// The threads that leave the region also take part in the loops behind the
// cancellation.
static void canceled(number first, number last) {
  int skipped = 0;
#pragma omp parallel num_threads(3) reduction(+ : skipped)
  {
#pragma omp cancel parallel if (omp_get_cancellation())
#pragma omp for schedule(dynamic)
    for (number i = first; i < last; ++i)
      ++skipped;
  }
  printf("canceled %d\n", omp_get_cancellation() ? 0 : skipped);
}

int main(void) {
  worksharing(MIDDLE - 10, MIDDLE + 13);
  worksharing(ULLONG_MAX - 1040, ULLONG_MAX - 1009);
  worksharing(MIDDLE + 1, 5);
  chunks(10, INT_MAX - 1, LLONG_MAX / 2);
  chunks(33, INT_MAX - 2, LLONG_MAX / 3);
  chunks(0, INT_MIN + 40, 100);
  ordered(MIDDLE - 5, MIDDLE + 6);
  teams_and_tasks(MIDDLE - 9, MIDDLE + 20);
  teams_and_tasks(ULLONG_MAX - 1040, ULLONG_MAX - 1009);
  canceled(MIDDLE - 5, MIDDLE + 6);
  return 0;
}
