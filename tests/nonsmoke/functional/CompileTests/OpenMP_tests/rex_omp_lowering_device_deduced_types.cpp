#include <cstdio>

static float data[16];

// The code of the device has copies of the variables.  `decltype(x)` still
// means the type of the variable there.
int main() {
  int result = 0, y = 5;
#pragma omp target map(tofrom : result) firstprivate(y)
  {
    decltype(y) copy = y;
    copy += 1;
    decltype((copy)) alias = copy;
    alias += 1;
    result = 10 * y + copy;
  }
#pragma omp target teams distribute parallel for map(tofrom : data)
  for (decltype(y) i = 0; i < 16; ++i) {
    decltype(data[0] + 0) value = i;
    data[i] = value * 2;
  }
  int kinds = 0;
#pragma omp target map(tofrom : kinds)
  {
    constexpr int one = 1;
    constexpr int list[] = {1, 2};
    decltype(one) copy = 2;
    decltype(list) copies = {3, 4};
    __typeof__(one) third = 5;
    __typeof__(list) fourth = {6, 7};
    const decltype(copy) *first = &copy;
    const decltype(copy) *second = &copies[1];
    const __typeof__(third) *third_pointer = &third;
    kinds = 1000 * fourth[1] + 100 * *third_pointer + 10 * *first + *second;
  }
  decltype(data[0] > 0 ? 1 : 2) k;
#pragma omp target parallel for map(tofrom : data)
  for (k = 0; k < 16; ++k)
    data[k] += 1;
  std::printf("%d %g %d\n", result, data[15], kinds);
  return 0;
}
