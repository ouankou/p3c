#include <cstdio>

static int in_construct() {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result)
#pragma omp single
  {
    try {
      throw 3;
    } catch (int value) {
      result += value;
    } catch (...) {
      result = 9;
    }
  }
  return result;
}

static int in_task(int n) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result)
#pragma omp single
#pragma omp task shared(result) firstprivate(n)
  try {
    for (int i = 0; i < 5; ++i)
      if (i == n)
        throw i * 1.5;
    result = 1;
  } catch (const double &value) {
    result = (int)(10 * value);
  }
  return result;
}

static int in_handler() {
  int result = 0;
  try {
    throw 3;
  } catch (int value) {
#pragma omp parallel num_threads(2) shared(result)
    try {
      throw value + 1;
    } catch (int again) {
#pragma omp critical
      result += again;
    }
  }
  return result;
}

int main() {
  std::printf("%d %d %d %d\n", in_construct(), in_task(3), in_task(7),
              in_handler());
  return 0;
}
