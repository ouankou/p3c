#include <omp.h>
#include <stdio.h>

// A teams construct can have a condition since OpenMP 5.2, and one team if it
// is false.
static int count(int n) {
  int teams = 0;
#pragma omp teams if (n > 5) num_teams(n) reduction(+ : teams)
  teams += omp_get_num_teams() == (n > 5 ? n : 1);
  return teams;
}

static int in_one_team(int n) {
  int teams = 0;
#pragma omp teams if (teams : n > 5) reduction(+ : teams)
  teams++;
#pragma omp teams num_teams(1) reduction(+ : teams)
  {
#pragma omp distribute parallel for num_threads(2) reduction(+ : teams)        \
    dist_schedule(static, 3)
    for (int i = 0; i < n; i++)
      teams += i;
  }
  return teams;
}

static int next(int *calls) { return ++*calls; }

// The condition is evaluated even if there is one team anyway.
static int condition_calls(void) {
  int calls = 0, teams = 0;
#pragma omp teams num_teams(1) if (teams : next(&calls)) reduction(+ : teams)
  teams++;
  return 10 * teams + calls;
}

// Outside of any team, a distributed loop runs as a whole.
static int without_teams(int n) {
  int sum = 0;
#pragma omp distribute dist_schedule(static, 2)
  for (int i = n; i > 0; i -= 3)
    sum += i;
  return sum;
}

// The teams share the iterations of a loop, and each one has its own sum. The
// threads that a team starts in the loop change nothing about that.
static int loop_in_teams(int n) {
  int sum = 0, uses_original = 0;
  int *original = &sum;
#pragma omp teams num_teams(3)
#pragma omp loop bind(teams) reduction(+ : sum, uses_original)
  for (int i = 0; i < n; i++) {
    int value = 0;
#pragma omp parallel num_threads(2) reduction(max : value)
    value = i;
    sum += value;
    uses_original += &sum == original;
  }
  return uses_original == 0 ? sum : -1;
}

static void check(const char *name, int value, int expected) {
  if (value != expected)
    printf("%s: %d instead of %d\n", name, value, expected);
}

int main(void) {
  check("false condition", count(3), 1);
  check("true condition", count(6), 6);
  check("one team", in_one_team(4), 7);
  check("condition of one team", condition_calls(), 11);
  check("without teams", without_teams(10), 22);
  check("loop in teams", loop_in_teams(20), 190);
  return 0;
}
