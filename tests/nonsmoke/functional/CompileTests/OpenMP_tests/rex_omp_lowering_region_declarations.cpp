// Declarations and assembler code that belong directly to a region
#include <cstdio>

namespace constants {
int value = 4;
} // namespace constants

namespace functions {
int twice(int x) { return 2 * x; }
} // namespace functions

int main() {
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
    static_assert(sizeof(char) == 1, "the size of char");
    using constants::value;
    namespace other = constants;
    using namespace functions;
    using number = int;
    number n = value + other::value;
    __asm__("" : "+r"(n));
    sum += twice(n);
#pragma omp task shared(sum)
    {
      using functions::twice;
      __asm__("" : : "r"(value));
#pragma omp atomic
      sum += twice(value);
    }
#pragma omp taskwait
  }
  std::printf("%d\n", sum);
}
