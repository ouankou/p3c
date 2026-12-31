// The directives need all functions that using declarations and directives make
// visible. No other code calls them.
#include "rex_openmp_used_names.h"

using library::global_value;

namespace application {
using facade::value;

int run(int n, double x, char *s, library::derived object) {
  int count = 0;
#pragma omp parallel if (value(n) > 0) num_threads(*value(x))                  \
    reduction(+ : count)
  count += 1;
#pragma omp parallel if (**value("x") > 0) num_threads(***value(s, n))         \
    reduction(+ : count)
  count += 1;
#pragma omp parallel if (global_value(n) > 0) num_threads(*global_value(x))    \
    reduction(+ : count)
  count += 1;
#pragma omp parallel if (**global_value("x") > 0) reduction(+ : count)
  count += 1;
#pragma omp parallel if (object.member(n) > 0) num_threads(*object.member(x))  \
    reduction(+ : count)
  count += 1;
#pragma omp parallel if (**object.member("x") > 0) reduction(+ : count)
  count += 1;
  {
    using library::other;
#pragma omp parallel if (other(n) > 0) num_threads(*other(x))                  \
    reduction(+ : count)
    count += 1;
  }
  return count;
}
} // namespace application

int run(int n, double x) {
  int count = 0;
  using namespace library;
#pragma omp parallel if (other(n) > 0) num_threads(*other(x))                  \
    reduction(+ : count)
  count += 1;
#pragma omp parallel if (value(n) > 0) num_threads(*value(x))                  \
    reduction(+ : count)
  count += 1;
#pragma omp parallel if (**value("x") > 0) reduction(+ : count)
  count += 1;
  return count;
}
