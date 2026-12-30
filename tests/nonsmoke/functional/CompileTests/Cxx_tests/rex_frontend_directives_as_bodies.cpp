// Directives in front of statements that have no braces around them
struct counter {
  int count = 0;
  int add(int times) {
    while (times--)
#pragma omp atomic
      count++;
    return count;
  }
};

static int in_branches(int value) {
  if (value == 0)
#pragma omp atomic
    value++;
  else if (value == 1)
  // A comment
#pragma omp critical
    value += 10; // and another one
  else
#pragma omp critical
  {
    value += 100;
  }
  if (value > 0)
#pragma omp parallel num_threads(1)
  {
    int step = 1;
    value += step;
  }
  if (value > 0)
#pragma omp critical
    try {
      value++;
    } catch (...) {
    }
  return value;
}

static int in_loops(int size) {
  int sum = 0;
  for (int i = 0; i < size; i++)
#pragma omp parallel for reduction(+ : sum)
    for (int k = 0; k < size; k++)
#pragma omp critical
      sum++;
  do
#pragma omp atomic
    sum++;
  while (sum < 6);
  int values[] = {1, 2, 3};
  for (int value : values)
#pragma omp critical
    sum += value;
  auto add = [&sum](int value) {
    if (value > 0)
#pragma omp atomic
      sum += value;
  };
  add(5);
  add(-5);
  return sum;
}

static int behind_labels(int value) {
again:
#pragma omp atomic
  value++;
  switch (value) {
  case 1:
#pragma omp atomic
    value++;
    break;
  default:
#pragma omp critical
    value += 5;
  }
  if (value < 6)
    goto again;
  return value;
}

// Other pragmas in front of the directives
#define ATOMIC _Pragma("omp atomic")
static int with_other_pragmas(int size) {
  int sum = 0;
  if (size > 0)
#pragma weird one
#pragma omp parallel num_threads(1)
#pragma weird two
#pragma omp for reduction(+ : sum)
    for (int i = 0; i < size; ++i)
      sum += i;
  if (size > 1)
#pragma weird three
#pragma omp critical
    sum++;
  if (size > 1)
    ATOMIC sum++;
#ifndef REX_MISSING
  if (size > 1)
#pragma omp atomic
    sum++;
#endif
  return sum;
}

int main() {
  counter counter;
  if (counter.add(3) != 3)
    return 1;
  if (in_branches(0) != 3 || in_branches(1) != 13 || in_branches(2) != 104)
    return 2;
  if (in_loops(2) != 17)
    return 3;
  if (behind_labels(0) != 8 || behind_labels(7) != 13)
    return 4;
  return with_other_pragmas(4) != 9 ? 5 : 0;
}
