#include <omp.h>
#include <stdio.h>

// The clauses of directives without a statement have any expression.

struct size {
  int count, limit;
};
#define TWO 2
static int next(void) {
  static int value = 0;
  return ++value;
}
static int choose(int kind, int *data) {
  switch (kind) {
  case 0: {
#pragma omp target update to(data[0 : 4]) if (sizeof(struct size) > TWO * 100)
    data[0]++;
#pragma omp target enter data map(to : data[0 : 4]) if (((struct size *)data)  \
                                                            -> count < 0)
  } break;
  case 1:
    data[2] = 4;
#pragma omp target exit data map(from : data[0 : 4]) if (0)                    \
    device((int)sizeof(struct size) - 8)
  }
  if (kind == 5)
    goto done;
  {
#pragma omp flush
#pragma omp taskwait
  }
  data[1]++;
done:;
#pragma omp target update from(                                                \
        data[0 : 4]) if (target update : kind > 100 ? 'a' : 0)
  return data[0] * 10 + data[1];
}
int main(void) {
  int data[4] = {1, 2, 3, 4}, sum = 0;
  struct size size = {4, 5}, *address = &size;
  for (int kind = 0; kind < 6; ++kind)
    printf("%d\n", choose(kind, data));
#pragma omp parallel num_threads(TWO) reduction(+ : sum)
  {
#pragma omp for
    for (int i = 0; i < address->count; ++i) {
      sum += i;
#pragma omp cancel for if (((struct size *)data)->count == 1 && address->limit)
      sum += 1;
#pragma omp cancellation point for
    }
#pragma omp barrier
#pragma omp cancel parallel if ((address->limit + (int)sizeof(size)) < 0)
  }
#pragma omp target enter data map(to : data) if (next() > 1)
#pragma omp target exit data map(from : data) if (next() > 5)                  \
    device(omp_get_initial_device())
  int after = next();
  for (int i = 0; i < 2; ++i) {
    if (i)
      after++;
#pragma omp target update to(data) if (next() < 0)
  }
  after += ({
    int value = next();
#pragma omp target update to(data) if (value < 0)
    value;
  });
  omp_depend_t object;
#pragma omp depobj(object) depend(inout : sum)
#pragma omp depobj(object) update(in)
  printf("%d %d\n", sum, after);
  return 0;
}
