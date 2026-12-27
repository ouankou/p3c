// Regions that use functions which only a prototype in a block declares
#include <cstdio>

namespace outer {
namespace inner {
int around_the_region() {
  int defined_after(int = 2);
  int overloaded(int), overloaded(double);
  int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  {
    int in_the_region();
    result += defined_after() + overloaded(1) + overloaded(1.0);
    result += in_the_region();
  }
  return result;
}

int defined_after(int x) { return 10 * x; }
int overloaded(int) { return 100; }
int overloaded(double) { return 1000; }
int in_the_region() { return 10000; }
} // namespace inner
} // namespace outer

struct object {
  int value;
  int member() {
    int with_object(object &);
    int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
    result += with_object(*this);
    return result;
  }
};

int with_object(object &x) { return x.value; }

int hidden(double value) { return 100 + static_cast<int>(value); }
int with_default(int value);

int in_blocks() {
  int hidden(int value), with_default(int value = 5);
  int result = 0;
#pragma omp parallel num_threads(2) reduction(+ : result)
  {
    result += hidden(1.5) + with_default();
    int declared_in_region(int value);
#pragma omp task shared(result)
#pragma omp atomic
    result += hidden(2.5) + with_default() + declared_in_region(7);
#pragma omp taskwait
  }
  return result;
}

int hidden_only_there() { return hidden(1); }
int hidden(int value) { return 2 * value; }
int with_default(int value) { return value; }
int declared_in_region(int value) { return 3 * value; }

int main() {
  object x = {3};
  std::printf("%d %d\n", outer::inner::around_the_region(), x.member());
  std::printf("%d %d\n", in_blocks(), hidden_only_there());
  return 0;
}
