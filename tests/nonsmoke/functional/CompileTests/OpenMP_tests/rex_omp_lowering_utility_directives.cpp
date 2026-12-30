#include <cstdio>

template <typename T> static T in_template(T value) {
#pragma omp nothing
#pragma omp assume no_openmp
  {
    value += 1;
  }
#pragma omp taskyield
#pragma omp unroll
  for (int i = 0; i < 3; i++)
    value++;
#pragma omp error at(execution) severity(warning) message("template")
  return value;
}

struct Counter {
  int count = 1;
  void increase() {
#pragma omp taskyield
#pragma omp assume holds(count > 0)
    {
      count++;
    }
  }
};

static int in_lambda(int start) {
  auto add = [&](int step) {
#pragma omp nothing
#pragma omp taskyield
#pragma omp assume no_openmp
    {
      start += step;
    }
#pragma omp unroll
    for (int i = 0; i < 3; i++)
      start++;
  };
  add(4);
  return start;
}

static int nested(int value) {
#pragma omp assume no_parallelism
#pragma omp assume no_openmp_routines
  {
    value++;
#pragma omp parallel reduction(+ : value) num_threads(2)
#pragma omp assume holds(value >= 0)
    {
      value++;
    }
  }
#pragma omp unroll
  for (int i = 0; i < 3; i++)
#pragma omp unroll
    for (int j = 0; j < 3; j++) {
      if (j == 1)
        continue;
#pragma omp unroll full
      for (int k = 0; k < 4; k++)
        value += k;
    }
  return value;
}

static int as_substatement(int value) {
  if (value == 0)
#pragma omp assume no_openmp
    value = 1;
  else
#pragma omp assume no_openmp
    value = 2;
  switch (value) {
  case 1:
#pragma omp nothing
    value = 5;
    break;
  default:
#pragma omp assume no_openmp
    value = 6;
#pragma omp nothing
  }
  return value;
}

// A nothing directive is no statement, so these have the one after it.
static int before_statements(int value) {
  if (value == 0)
#pragma omp nothing
    value = 7;
  else
#pragma omp nothing
    value = 8;
  for (int i = 0; i < 2; i++)
#pragma omp nothing
    value++;
#pragma omp parallel num_threads(2)
#pragma omp nothing
#pragma omp single
#pragma omp nothing
#pragma omp nothing
  value++;
#pragma omp parallel for num_threads(2) reduction(+ : value)
#pragma omp nothing
  for (int i = 0; i < 10; i++)
    value += i;
  return value;
}

// The lines around the directives keep their order.
static int among_conditionals(int value) {
#ifdef __cplusplus
  // the directive
#pragma omp assume no_openmp
  // the block
#ifndef REX_MISSING
  {
    value++;
  }
#endif
#endif
#if __cplusplus > 1
#pragma omp unroll
#ifndef REX_MISSING
  for (int i = 0; i < 3; i++)
    value++;
#else
  for (int i = 0; i < 5; i++)
    value++;
#endif
#endif
  return value;
}

int main() {
  Counter counter;
  counter.increase();
  std::printf("%d %g %d\n", in_template(1), in_template(2.5), counter.count);
  std::printf("%d %d %d\n", in_lambda(1), nested(1), as_substatement(1));
  std::printf("%d %d\n", as_substatement(0), among_conditionals(0));
  std::printf("%d %d\n", before_statements(0), before_statements(1));
}
