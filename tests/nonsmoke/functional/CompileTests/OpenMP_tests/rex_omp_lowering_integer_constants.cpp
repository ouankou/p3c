// Constants in the headers and clauses of loops have the values that the
// target computes.
#include <cstdio>

namespace {
constexpr int negative = -8;
enum Shift : signed char { one = 1, seven = 7 };
constexpr unsigned char narrow = 260;
volatile const int changing = 3;
} // namespace

// The default argument is not the value of a constant parameter.
static long count_pairs(const int n = 3) {
  long sum = 0;
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++)
      sum++;
  return sum;
}

enum class power : bool { off, on };

int main() {
  long shifted = 0;
#pragma omp parallel for reduction(+ : shifted)
  for (int i = negative >> one; i < 4; i++)
    shifted += i + 10;

  long flags = 0;
#pragma omp parallel for reduction(+ : flags)
  for (int i = 0; i < static_cast<int>(static_cast<bool>(256)); i++)
    flags++;

  long bits = 0;
#pragma omp parallel for collapse(2) reduction(+ : bits)
  for (int i = 0; i < static_cast<int>(static_cast<unsigned _BitInt(1)>(2));
       i++)
    for (int j = 0; j < 3; j++)
      bits++;
#pragma omp parallel for collapse(2) reduction(+ : bits)
  for (int i = 0; i < static_cast<int>(static_cast<unsigned _BitInt(1)>(3));
       i++)
    for (int j = 0; j < 4; j++)
      bits += 10;

  long wide = 0;
#pragma omp parallel for reduction(+ : wide)
  for (long i = (1L << 40) - 3; i < 1L << 40; i++)
    wide += i % seven;

  long narrowed = 0;
#pragma omp parallel for reduction(+ : narrowed) schedule(static, narrow)
  for (int i = 0; i < narrow * 4; i++)
    narrowed += i;

  long steps = 0;
#pragma omp parallel for reduction(+ : steps)
  for (int i = 0; i < 30; i += changing)
    steps++;

  long unrolled = 0;
#pragma omp unroll partial((-9 >> one) + seven)
  for (int i = 0; i < 11; i++)
    unrolled += i;

  long switches = 0;
#pragma omp parallel for collapse(2) reduction(+ : switches)
  for (int i = 0; i < static_cast<int>(static_cast<power>(2)); i++)
    for (int j = 0; j < 3; j++)
      switches++;

  std::printf("%ld %ld %ld %ld %ld\n", shifted, flags, bits, wide, switches);
  std::printf("%ld %ld %ld\n", narrowed, steps, unrolled);
  std::printf("%ld %ld\n", count_pairs(), count_pairs(50));
}
