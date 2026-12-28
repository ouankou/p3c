/* The statement that a control statement controls can be a loop with pragmas. */
int count(int n) {
  int sum = 0;
  for (int i = 0; i < n; ++i)
#pragma clang loop vectorize(enable)
    for (int j = 0; j < n; ++j)
#pragma unroll 2
      for (int k = 0; k < j; ++k)
        sum += k;
  if (sum == 0)
#pragma unroll 2
    for (int i = 0; i < n; ++i)
      sum += i;
  else
#pragma nounroll
    while (sum % 7)
      ++sum;
  do
#pragma clang loop unroll(disable)
    for (int i = 0; i < n; ++i)
      sum += i;
  while (sum < 100);
  switch (n)
#pragma nounroll
    for (; n > 0; --n)
    case 1:
      ++sum;
again:
#pragma unroll 2
  for (int i = 0; i < 2; ++i) {
    int next = sum + i;
    sum = next;
  }
  if (sum < 0)
    goto again;
  return sum;
}
