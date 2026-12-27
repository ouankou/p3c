// The pragmas in front of loops keep their spelling: GCC knows `GCC unroll`,
// but not `unroll`.

enum { factor = 2 };

static int sum(const int *values, int length) {
  int result = 0;
#pragma GCC unroll 4
  for (int i = 0; i < length; ++i)
    result += values[i];
#pragma GCC unroll factor + 1
  for (int i = 0; i < length; ++i)
    result += values[i];
#pragma GCC unroll 0
  for (int i = 0; i < length; ++i)
    result += values[i];
#pragma GCC unroll 1
  while (length > 4)
    result += values[--length];
#pragma unroll
  for (int i = 0; i < length; ++i)
    result += values[i];
#pragma unroll 3
  for (int i = 0; i < length; ++i)
    result += values[i];
#pragma unroll 1
  for (int i = 0; i < length; ++i)
    result += values[i];
#pragma nounroll
  for (int i = 0; i < length; ++i)
    result += values[i];
#pragma unroll_and_jam 2
  for (int i = 0; i < length; ++i)
    for (int j = 0; j < length; ++j)
      result += values[j];
#pragma unroll_and_jam
  for (int i = 0; i < length; ++i)
    for (int j = 0; j < length; ++j)
      result += values[j];
#pragma nounroll_and_jam
  for (int i = 0; i < length; ++i)
    for (int j = 0; j < length; ++j)
      result += values[j];
#pragma clang loop unroll_count(2)
#pragma clang loop vectorize(enable)
  for (int i = 0; i < length; ++i)
    result += values[i];
  return result;
}

int main(void) {
  const int values[] = {1, 2, 3, 4, 5, 6};
  return sum(values, 6) - 244;
}
