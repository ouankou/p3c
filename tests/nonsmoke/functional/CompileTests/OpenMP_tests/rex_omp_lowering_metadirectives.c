// The program chooses among the variants of metadirectives.
#include <omp.h>
#include <stdio.h>

enum { N = 40, YES = 1, NO = 0 };

static int errors = 0;

static void check(const char *what, int value, int expected) {
  if (value != expected) {
    printf("%s: %d instead of %d\n", what, value, expected);
    ++errors;
  }
}

// The number of threads that run a loop with 40 iterations
static int choose(int n) {
  int threads[N];
#pragma omp metadirective when(                                                \
        user = {condition(n > 20)} : parallel for num_threads(4)               \
            schedule(static, 1))                                               \
        when(user = {condition(n > 10)} : parallel for num_threads(3)          \
                 schedule(static, 1)) when(user = {condition(n > 5)} :)        \
                 otherwise(parallel for num_threads(2) schedule(static, 1))
  for (int i = 0; i < N; ++i)
    threads[i] = omp_get_num_threads();
  return threads[N - 1];
}

// The old name of the otherwise clause, and none
static int choose_default(int n) {
  int count = 0;
#pragma omp metadirective when(user = {condition(n > 5)} : single) default(    \
        parallel num_threads(3) reduction(+ : count))
  count += 1;
#pragma omp metadirective when(                                                \
        user = {condition(n > 5)} : parallel num_threads(4)                    \
            reduction(+ : count))
  count += 10;
  return count;
}

static int constant(void) {
  int count = 0;
#pragma omp metadirective when(                                                \
        user = {condition(NO)} : parallel num_threads(4) reduction(+ : count)) \
    when(user = {condition(YES)} : parallel num_threads(3)                     \
             reduction(+ : count))                                             \
    otherwise(parallel num_threads(2) reduction(+ : count))
  count += 1;
  return count;
}

// A higher score is first. Without scores, the order of the clauses counts.
static int scores(int first, int second, int third) {
  int count = 0;
#pragma omp metadirective when(                                                \
        user = {condition(first)} : parallel num_threads(2)                    \
            reduction(+ : count))                                              \
    when(user = {condition(score(3) : second)} : parallel num_threads(3)       \
             reduction(+ : count))                                             \
    when(user = {condition(score(5) : third)} : parallel num_threads(4)        \
             reduction(+ : count)) otherwise(nothing)
  count += 1;
  return count;
}

// The constructs around a metadirective
static int constructs(void) {
  int teams = 0, inner = 0, both = 0;
#pragma omp parallel num_threads(3) reduction(+ : teams, inner, both)
  {
    // One loop for all threads
#pragma omp metadirective when(construct = {parallel} : for) otherwise(        \
        parallel for reduction(+ : teams))
    for (int i = 0; i < N; ++i)
      teams += 1;
    // The parallel construct is not in a teams construct.
#pragma omp metadirective when(construct = {teams, parallel} : single)         \
    when(construct = {for } : single) otherwise(critical)
    inner += 1;
#pragma omp for
    for (int i = 0; i < 6; ++i) {
      // The second clause names more constructs.
#pragma omp metadirective when(construct = {parallel} : nothing)               \
    when(construct = {parallel, for } : parallel num_threads(2)                \
                          reduction(+ : both)) otherwise(nothing)
      both += 1;
    }
  }
  return teams * 100 + inner * 20 + both;
}

// A condition has no score, and the kind of the device is worth one point.
static int traits(int n) {
  int count = 0;
#pragma omp metadirective when(                                                \
        user = {condition(n > 5)} : parallel num_threads(2)                    \
            reduction(+ : count))                                              \
    when(device = {kind(host)} : parallel num_threads(3) reduction(+ : count)) \
    otherwise(nothing)
  count += 1;
#pragma omp metadirective when(device = {kind(nohost)} : parallel num_threads( \
                                       4) reduction(+ : count))                \
    when(device = {arch("nvptx64")} : parallel num_threads(4)                  \
             reduction(+ : count))                                             \
    when(implementation = {vendor(amd)} : parallel num_threads(4)              \
             reduction(+ : count))                                             \
    when(implementation = {vendor(llvm)} : parallel num_threads(2)             \
             reduction(+ : count))
  count += 10;
  // The first selector asks for less than the second one, which is false for
  // small numbers.
#pragma omp metadirective when(device = {kind(host)} : parallel num_threads(2) \
                                   reduction(+ : count))                       \
    when(device = {kind(host)},                                                \
             user = {condition(n > 5)} : parallel num_threads(3)               \
                 reduction(+ : count))
  count += 100;
  return count;
}

static int devices(int device) {
  int count = 0;
#pragma omp metadirective when(                                                \
        target_device = {device_num(device), kind(nohost)} : nothing)          \
    when(target_device = {device_num(device),                                  \
                              kind(host)} : parallel num_threads(2)            \
             reduction(+ : count))
  count += 1;
#pragma omp metadirective when(                                                \
        target_device = {device_num(device)} : parallel num_threads(3)         \
            reduction(+ : count)) otherwise(nothing)
  count += 10;
#pragma omp metadirective when(device = {kind(any)} : parallel num_threads(4)  \
                                   reduction(+ : count))
  count += 100;
  return count;
}

// Directives without a region
static int stand_alone(int n) {
  int values[4] = {0}, wrong = 0;
#pragma omp parallel num_threads(4) reduction(+ : wrong)
  {
    values[omp_get_thread_num()] = 1;
#pragma omp metadirective when(user = {condition(n > 5)} : barrier)            \
    otherwise(barrier)
    int sum = 0;
    for (int i = 0; i < 4; ++i)
      sum += values[i];
    wrong += sum != 4;
#pragma omp barrier
#pragma omp master
    {
#pragma omp task shared(values)
      values[0] = 5;
      if (n > 5) {
#pragma omp metadirective when(user = {condition(n > 7)} : taskwait)           \
    otherwise(taskwait)
        wrong += values[0] != 5;
      }
#pragma omp taskwait
    }
    values[omp_get_thread_num()] = 7;
    // No statement follows.
#pragma omp metadirective when(user = {condition(n > 7)} : barrier)            \
    when(user = {condition(n > 3)} :)
  }
  for (int i = 0; i < 4; ++i)
    wrong += values[i] != 7;
  return wrong;
}

// The variants of an outer directive belong to the context of an inner one.
static int nested(int n) {
  int count = 0;
#pragma omp metadirective when(                                                \
        user = {condition(n > 5)} : parallel num_threads(3)                    \
            reduction(+ : count))
  {
#pragma omp metadirective when(construct = {parallel} : for) otherwise(        \
        parallel for num_threads(2) reduction(+ : count))
    for (int i = 0; i < N; ++i)
      count += omp_get_num_threads();
#pragma omp metadirective when(user = {condition(n > 10)} : critical)          \
    otherwise(nothing)
    {
#pragma omp metadirective when(construct = {parallel},                         \
                                   user = {condition(n > 20)} : masked)        \
    otherwise(nothing)
      count += 1000;
    }
  }
  return count;
}

// A statement of another statement
static int statements(int n) {
  int count = 0;
  if (n > 3)
#pragma omp metadirective when(                                                \
        user = {condition(n > 5)} : parallel num_threads(2)                    \
            reduction(+ : count))
    count += 1;
  else
    count += 100;
  for (int i = 0; i < 2; ++i)
#pragma omp metadirective when(                                                \
        user = {condition(i == n)} : parallel num_threads(3)                   \
            reduction(+ : count)) otherwise(parallel for num_threads(2)        \
                                                reduction(+ : count))
    for (int j = 0; j < 5; ++j)
      count += 10;
  switch (n) {
  case 1:
#pragma omp metadirective when(user = {condition(n > 5)} : single)
    count += 1000;
    break;
  default:
    count += 2000;
  }
  return count;
}

static int sections(int n) {
  int count = 0;
#pragma omp metadirective when(                                                \
        user = {condition(n > 5)} : parallel sections num_threads(2)           \
            reduction(+ : count)) otherwise(sections reduction(+ : count))
  {
#pragma omp section
    count += omp_get_num_threads();
#pragma omp section
    count += 10;
  }
#pragma omp parallel num_threads(3)
#pragma omp metadirective when(user = {condition(n > 5)} : atomic)             \
    otherwise(single)
  count += 100;
  return count;
}

int main(void) {
  omp_set_max_active_levels(2);
  check("first variant", choose(30), 4);
  check("second variant", choose(20), 3);
  check("no directive", choose(10), 1);
  check("otherwise", choose(5), 2);
  check("default", choose_default(1), 13);
  check("no default", choose_default(6), 41);
  check("constants", constant(), 3);
  check("highest score", scores(1, 1, 1), 4);
  check("second score", scores(1, 1, 0), 3);
  check("no score", scores(1, 0, 0), 2);
  check("no true condition", scores(0, 0, 0), 1);
  check("constructs", constructs(), 4072);
  check("traits", traits(6), 323);
  check("less traits", traits(5), 223);
  check("devices", devices(omp_get_initial_device()), 432);
  check("invalid device", devices(omp_invalid_device), 411);
  check("stand-alone", stand_alone(8), 0);
  check("other stand-alone", stand_alone(4), 0);
  check("nested", nested(3), 1080);
  check("nested in parallel", nested(6), 3120);
  check("nested in critical", nested(11), 3120);
  check("nested in masked", nested(30), 1120);
  check("statements", statements(6), 2102);
  check("other statements", statements(1), 1300);
  check("sections", sections(6), 312);
  check("other sections", sections(1), 111);
  return errors != 0;
}
