// Directives written with _Pragma, alone and in macros. A lost directive
// changes the number of threads that count.
#include <stdio.h>

#define TEXT(X) #X
#define PRAGMA(X) _Pragma(TEXT(X))
#define THREADS 3
#define TEAM PRAGMA(omp parallel num_threads(THREADS))
#define COUNT(V) _Pragma("omp atomic") V++
#define LOCKED(S) _Pragma("omp critical") { S; }
#define BARRIER _Pragma("omp barrier")
#define PARALLEL_FOR(CLAUSES)                                                  \
  PRAGMA(omp parallel for num_threads(THREADS) CLAUSES) for
#define SUM(V, N)                                                              \
  PRAGMA(omp parallel for reduction(+ : V)) for (int k = 0; k < N; k++) V += k
#define TEAM_FOR TEAM _Pragma("omp for reduction(+ : sum)")
#define EMPTY_TEAM _Pragma("omp parallel") {}
#define EMPTY_REGIONS                                                          \
  _Pragma("omp parallel") {                                                    \
    _Pragma("omp single") {} _Pragma("omp for") for (int k = 0; k < 4; k++) {} \
  }                                                                            \
  _Pragma("omp parallel");
#define QUIET(S)                                                               \
  _Pragma("GCC diagnostic push")                                               \
  _Pragma("GCC diagnostic ignored \"-Wunused\"") S                             \
  _Pragma("GCC diagnostic pop")

_Pragma("omp declare target") int offset = 3;
_Pragma("omp end declare target") int own;
_Pragma("omp threadprivate(own)")

static int nested(int n) {
  int count = 0;
  if (n > 3)
    SUM(count, n);
  else
    _Pragma("omp parallel num_threads(3)") _Pragma("omp atomic") count++;
  for (int i = 0; i < 2; i++)
    TEAM COUNT(count);
  return count;
}

int main(void) {
  int count = 0, sum = 0, seen = 0;

  _Pragma("omp parallel num_threads(4)") COUNT(count);
  TEAM { COUNT(count); }
  TEAM LOCKED(count += 10)
  printf("%d\n", count);

  PARALLEL_FOR(reduction(+ : sum) schedule(static, 2))
  (int i = 0; i < 40; i++) sum += i + offset;
  TEAM_FOR for (int i = 0; i < 10; i++) sum += i;
  SUM(sum, 5);
  printf("%d\n", sum);

  TEAM {
    own = 1;
    COUNT(count);
    BARRIER
    _Pragma("omp single") seen = count; _Pragma("omp barrier")
    LOCKED(seen += own) BARRIER
  }
  printf("%d %d\n", seen, own);
  printf("%d %d\n", nested(6), nested(2));

  EMPTY_TEAM
  EMPTY_REGIONS
#pragma omp parallel num_threads(2)
  EMPTY_TEAM

  QUIET(int unused = 3;)
  switch (seen) {
  case 0:
    { BARRIER } break;
  default:
    TEAM LOCKED(seen++) break;
  }
  printf("%d\n", seen);
  return 0;
}
