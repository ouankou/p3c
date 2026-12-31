// Metadirectives in templates, member functions and lambdas
#include <iostream>
#include <omp.h>
#include <vector>

static int errors = 0;

static void check(const char *what, int value, int expected) {
  if (value != expected) {
    std::cout << what << ": " << value << " instead of " << expected << "\n";
    ++errors;
  }
}

template <int Limit, class T> T sum(const std::vector<T> &values) {
  T total = 0;
#pragma omp metadirective when(                                                \
        user = {condition(Limit > 100)} : parallel for reduction(+ : total)    \
            num_threads(4))                                                    \
        when(user = {condition(values.size() >                                 \
                                   Limit)} : parallel for reduction(+ : total) \
                 num_threads(3) schedule(static, 1)) otherwise(nothing)
  for (std::size_t i = 0; i < values.size(); ++i)
    total += values[i] + omp_get_num_threads();
  return total;
}

struct Counter {
  int limit;
  int count = 0;
  bool isLarge() const { return limit > 10; }

  int run(int n) {
    int result = 0;
#pragma omp metadirective when(                                                \
        user = {condition(n > limit)} : parallel num_threads(3)                \
            reduction(+ : result))                                             \
    when(user = {condition(isLarge())} : parallel num_threads(2)               \
             reduction(+ : result))
    {
      const int step = 2;
      result += step;
    }
#pragma omp parallel num_threads(4)
#pragma omp metadirective when(user = {condition(this->limit > 10)} : atomic)  \
    otherwise(critical)
    count += 1;
    return result * 10 + count;
  }
};

static int lambdas(int n) {
  const auto count = [n](int step) {
    int result = 0;
#pragma omp metadirective when(                                                \
        user = {condition(n > step)} : parallel num_threads(3)                 \
            reduction(+ : result)) otherwise(nothing)
    result += [step] { return step * 2; }();
    return result;
  };
  int all = 0;
#pragma omp metadirective when(                                                \
        user = {condition(n > 5)} : parallel num_threads(2)                    \
            reduction(+ : all))
  {
    std::vector<int> values(3, 1);
    for (int value : values)
      all += value;
  }
  return count(4) * 100 + all;
}

int main() {
  const std::vector<int> ints(12, 1);
  const std::vector<double> doubles(5, 0.5);
  check("small limit", sum<10>(ints), 48);
  check("large limit", sum<200>(ints), 60);
  check("no parallel loop", int(sum<10>(doubles) * 10), 75);
  Counter small{5}, large{20};
  check("condition on a member", small.run(6), 64);
  check("no condition", small.run(5), 28);
  check("call of a member", large.run(6), 44);
  check("lambda", lambdas(6), 2406);
  check("lambda without a region", lambdas(3), 803);
  return errors != 0;
}
