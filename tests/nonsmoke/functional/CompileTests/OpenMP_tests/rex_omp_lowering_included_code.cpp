// Regions of templates, classes and lambdas have code from other files.
#include <cstdio>
#include <vector>

template <typename T> T sum(T limit) {
  T total = 0;
#pragma omp parallel for reduction(+ : total)
  for (int i = 0; i < 3; ++i) {
#define OP +
#include "rex_omp_lowering_included_sum.inc"
#undef OP
  }
  return total;
}

template <typename F> void call(F function, int argument) {
  function(argument);
}

class Box {
  int limit = 7;

public:
  int grow() {
    int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
    {
#define OP -
#include "rex_omp_lowering_included_sum.inc"
#undef OP
    }
    return total;
  }
};

int count() {
  int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
#include "rex_omp_lowering_included_class.inc"
    struct Twice {
#include "rex_omp_lowering_included_class.inc"
      Counter first, second;
      int next() { return first.next() * second.next(); }
    };
    total += Counter().next() + Twice().next();
  }
  return total;
}

int main() {
  const int limit = 5;
  std::vector<int> values(3);
  int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
  {
    total += static_cast<int>(values.size());
    call(
        [&](int start) {
#define OP +
#include "rex_omp_lowering_included_sum.inc"
#undef OP
          total += start + SUM_START;
        },
        3);
  }
  std::printf("%d %d %d %d\n", sum(4), Box().grow(), total, count());
}
