#include <stdio.h>

// Directives that need no code, or only a call of the runtime
static int sum_of_squares(int count) {
  int squares[64], sum = 0;
#pragma omp parallel
  {
#pragma omp nothing
#pragma omp for
#pragma omp unroll partial
    for (int i = 0; i < count; i++)
      squares[i] = i * i;
#pragma omp assume no_openmp_routines holds(count > 0)
    {
#pragma omp for reduction(+ : sum)
      for (int i = 0; i < count; i++)
        sum += squares[i];
#pragma omp barrier
    }
  }
#pragma omp unroll
  for (int i = 0; i < count; i++)
    sum -= i;
#pragma omp unroll partial
  for (int i = 0; i < count; i++)
    sum -= i;
  return sum;
}

static int in_tasks(void) {
  int finished = 0;
#pragma omp parallel
#pragma omp single
  for (int i = 0; i < 20; i++) {
#pragma omp task shared(finished)
    {
#pragma omp taskyield
#pragma omp atomic
      finished++;
    }
    if (i % 5 == 0) {
#pragma omp taskyield
    }
  }
  return finished;
}

static int on_device(void) {
  int values[16], sum = 0;
#pragma omp target teams distribute parallel for map(from : values)
  for (int i = 0; i < 16; i++) {
#pragma omp nothing
#pragma omp assume no_openmp
    {
      values[i] = i;
#pragma omp unroll
      for (int k = 0; k < 3; k++)
        values[i] += k;
    }
  }
  for (int i = 0; i < 16; i++)
    sum += values[i];
  return sum;
}

int main(void) {
  const char *text = "computed";
  printf("%d\n", sum_of_squares(50));
  printf("%d\n", in_tasks());
  printf("%d\n", on_device());
#pragma omp error at(execution) severity(warning) message("a \"message\"\\")
  if (text[0] == 'c') {
#pragma omp error at(execution) severity(warning) message(text)
  }
  // clang-format off
    #pragma omp error message("indented") severity(warning) at(execution)
  // clang-format on
  return 0;
}
