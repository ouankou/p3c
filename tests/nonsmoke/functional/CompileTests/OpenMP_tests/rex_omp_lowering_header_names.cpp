// Only directives use these functions and types of headers.
#include <cstdio>
#include <cstdlib>
#include <omp.h>
#include <stddef.h>
#include <stdint.h>

namespace {
int types(int n) {
  int threads = 0;
#pragma omp parallel num_threads((uint8_t)n) if (sizeof(max_align_t) > 1)
#pragma omp single
  threads = omp_get_num_threads();
  return threads;
}

struct Team {
  int size;
  int run() {
    int threads = 0;
#pragma omp parallel num_threads(atoi("3")) if (labs(size) > 2)
#pragma omp single
    threads = omp_get_num_threads();
    return threads;
  }
};
} // namespace

int main() {
  omp_set_dynamic(0);
  std::printf("%d %d %d\n", types(256 + 4), Team{-5}.run(), Team{2}.run());
}
