// The names of macros mean something only in a part of the file, also in
// templates, classes and lambdas.
#include <cstdio>

#define SIZE 3

template <typename T> T sum(T limit) {
#define START T(1)
  T total = START;
#pragma omp parallel for num_threads(2) reduction(+ : total)
  for (int i = 0; i < SIZE; ++i) {
#define PART (limit * T(2))
    total += PART + START;
  }
  return total + PART;
}

#undef SIZE
#define SIZE 5

class box {
  int value = 7;

public:
#define VALUE this->value
  int grow() {
    int total = 0;
#pragma omp parallel num_threads(2) reduction(+ : total)
    {
#define MEMBER value
      total += VALUE + MEMBER + SIZE;
    }
    return total + MEMBER;
  }
};

struct scale {
  int factor;
#define RESULT (x * factor)
  int operator()(int x) const { return RESULT; }
};

int main() {
  int total = 0;
  auto run = [&](int factor) {
#pragma omp parallel num_threads(2) reduction(+ : total)
    {
#define TWICE(x) ((x) * 2)
      total += TWICE(factor);
      auto inner = [&](int x) {
#define INNER 4
        return TWICE(x) + INNER;
      };
      total += inner(1) + scale{SIZE}(2);
    }
    return TWICE(factor) + INNER;
  };
  const int last = run(3);
  std::printf("%d %g %d %d %d\n", sum(4), sum(0.5), box().grow(), total, last);
}

#undef VALUE
