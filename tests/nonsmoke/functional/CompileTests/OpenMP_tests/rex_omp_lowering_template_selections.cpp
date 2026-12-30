#include <cstdio>

// The type of a template decides which value a minimum or maximum starts from.
template <typename T> static T largest(const T *values, int n) {
  T result = values[0];
#pragma omp parallel for reduction(max : result) num_threads(3)
  for (int i = 1; i < n; ++i)
    if (values[i] > result)
      result = values[i];
  return result;
}

template <typename T, typename Value = decltype(T() + 1)>
static Value smallest(const T *values, int n) {
  Value result = values[0], biggest = values[0];
#pragma omp parallel num_threads(4) reduction(min : result)
  {
#pragma omp for reduction(max : biggest) schedule(static, 1)
    for (int i = 0; i < n; ++i) {
      result = values[i] < result ? values[i] : result;
      biggest = values[i] > biggest ? values[i] : biggest;
    }
  }
  return result * 10 + biggest;
}

// The copies start from the limits of the type, whatever the variable contains.
template <typename T> static T starts() {
  T low = 5, high = 5;
#pragma omp parallel num_threads(1) reduction(max : low) reduction(min : high)
  {
    if (low < 5 && -(low + 1) <= high)
      low = 7;
    if (high > 100)
      high = 3;
  }
  return low * 10 + high;
}

template <typename T> static T parts(const T *values, int n, T *pointer) {
  T result[2] = {values[0], values[1]};
#pragma omp parallel for reduction(max : result) reduction(min : pointer[1 : 2])
  for (int i = 0; i < n; ++i) {
    if (values[i] > result[i % 2])
      result[i % 2] = values[i];
    if (values[i] < pointer[1 + i % 2])
      pointer[1 + i % 2] = values[i];
  }
#pragma omp parallel num_threads(1) reduction(min : result[ : 1])
  if (result[0] > 100)
    result[0] -= result[0] - 1;
  return result[0] * 10 + result[1];
}

int main() {
  const double numbers[] = {-3.5, -9, -4, -2.25, -7};
  const unsigned char bytes[] = {7, 200, 4, 9, 30, 6};
  const long long wide[] = {-(1LL << 40), 5, -(1LL << 50)};
  std::printf("%.2f %d %lld\n", largest(numbers, 5), largest(bytes, 6),
              largest(wide, 3));
  std::printf("%.2f %d %lld\n", smallest(numbers, 5), smallest(bytes, 6),
              smallest(wide, 3));
  std::printf("%d %u %d %d\n", starts<int>(), starts<unsigned>(),
              starts<signed char>(), starts<unsigned short>());
  std::printf("%lld %llu %.1f %.1f\n", starts<long long>(),
              starts<unsigned long long>(), starts<float>(), starts<double>());
  double small[] = {0, 1, -3};
  long long large[] = {0, 1LL << 60, 7};
  const double small_parts = parts(numbers, 5, small);
  const long long large_parts = parts(wide, 3, large);
  std::printf("%.2f %.2f %.2f %.2f\n", small_parts, small[0], small[1],
              small[2]);
  std::printf("%lld %lld %lld %lld\n", large_parts, large[0], large[1],
              large[2]);
  return 0;
}
