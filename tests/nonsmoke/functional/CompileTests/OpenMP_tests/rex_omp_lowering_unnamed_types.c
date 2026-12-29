// Outlined functions have parameters and variables of types without a name.
#include <stdio.h>

struct {
  int value;
  struct {
    int first, second;
  } pair;
} token = {1, {2, 3}}, tokens[2] = {{4, {5, 6}}, {7, {8, 9}}};
static union {
  int number;
  char bytes[8];
} storage = {10};
enum { low, high = 5 } level = high;
struct {
  int value;
} *link;

int main(void) {
  int result = 0;
#pragma omp parallel num_threads(2) firstprivate(token) reduction(+ : result)
  {
    token.value += 10;
    result += token.value + token.pair.second + tokens[1].pair.first;
  }
  printf("%d %d\n", result, token.value);
#pragma omp target map(tofrom : result)
  {
    result = token.pair.first + tokens[0].value + storage.number + level;
    tokens[1].value = low;
  }
  printf("%d %d\n", result, tokens[1].value);
#pragma omp task firstprivate(level, storage) shared(result)
  {
    storage.number += level;
    result = storage.number + (link == 0);
  }
#pragma omp taskwait
  printf("%d %d\n", result, storage.number);
  return 0;
}
