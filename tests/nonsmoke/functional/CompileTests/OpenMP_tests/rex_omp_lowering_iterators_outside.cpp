/* Loops whose iterator is declared outside, and loops in templates whose
   bounds are too far apart for a signed type. Clang's own programs crash, or
   their threads share the index of an unrolled loop, so this program checks its
   results itself. */
#include <climits>
#include <cstdio>
#include <string>
#include <vector>

static int errors = 0;

static void check(bool correct, int line) {
  if (!correct) {
    std::printf("line %d is wrong\n", line);
    errors++;
  }
}

template <typename Container> int count(Container &values) {
  int sum = 0;
  auto it = values.begin();
#pragma omp parallel for reduction(+ : sum)
  for (it = values.begin(); it < values.end(); ++it)
    sum += (int)it->size();
  return sum;
}

// These loops have few iterations. The second one runs backwards.
template <typename T> void distant(T first, T last, T step) {
  int count = 0, up = 0, down = 0;
  T end = first, start = last, largest = first, smallest = last, i;
  for (i = first; i < last; i += step, count++)
    end = i;
  for (i = last; i > first; i -= step)
    start = i;
#pragma omp parallel for reduction(+ : up) reduction(max : largest)            \
    lastprivate(i)
  for (i = first; i < last; i += step) {
    up++;
    largest = i > largest ? i : largest;
  }
  check(up == count && largest == end && i == T(end + step), __LINE__);
#pragma omp parallel for reduction(+ : down) reduction(min : smallest)         \
    schedule(dynamic)
  for (T i = last; i > first; i -= step) {
    down++;
    smallest = i < smallest ? i : smallest;
  }
  check(down == count && smallest == start, __LINE__);
  up = 0;
#pragma omp parallel for reduction(+ : up)
  for (T i = first; i <= end; i += step)
    up++;
  check(up == count, __LINE__);
}

int main() {
  distant(0ULL, 1ULL << 63, 1ULL << 62);
  distant(1ULL, ULLONG_MAX, (1ULL << 63) - 1);
  distant((1ULL << 61) + 5, ULLONG_MAX - (1ULL << 61), 1ULL << 61);
  distant(LLONG_MIN + (1LL << 61), LLONG_MAX - (1LL << 61), 1LL << 61);
  distant<unsigned>(1000000003, UINT_MAX - 1000000000, 1000000000);
  distant<signed char>(-100, 90, 30);

  std::vector<std::string> names = {"a", "b", "c", "d"};
  std::vector<std::string>::iterator it, last;
#pragma omp parallel
#pragma omp for lastprivate(last)
  for (it = names.begin(); it != names.end(); ++it) {
    *it += "!";
    last = it;
  }
  check(names[0] == "a!" && names[1] == "b!" && names[2] == "c!" &&
            names[3] == "d!",
        __LINE__);
  check(last == names.begin() + 3, __LINE__);

#pragma omp parallel for lastprivate(it) collapse(2) num_threads(2)
  for (it = names.begin(); it < names.end(); it += 2)
    for (int i = 0; i < 2; i++)
      if (i == 1)
        *it += "?";
  check(names[0] == "a!?" && names[1] == "b!" && names[2] == "c!?", __LINE__);
  check(it == names.end(), __LINE__);

  std::vector<std::string>::reverse_iterator back;
#pragma omp parallel for lastprivate(back) schedule(dynamic)
  for (back = names.rbegin(); back != names.rend(); back = back + 1)
    *back += "-";
  check(back == names.rend() && names[1] == "b!-", __LINE__);
  check(count(names) == 14, __LINE__);

  int numbers[40], *p;
  for (p = numbers; p < numbers + 40; p++)
    *p = p - numbers;
  for (int run = 0; run < 1000; run++) {
    int sum = 0;
#pragma omp parallel for reduction(+ : sum) num_threads(4)
#pragma omp unroll partial(4)
    for (p = numbers + 39; p >= numbers; p -= 2)
      sum += *p;
    check(sum == 400, __LINE__);
  }
  return errors;
}
