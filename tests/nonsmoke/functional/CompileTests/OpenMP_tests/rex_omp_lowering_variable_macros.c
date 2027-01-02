// Macros that stand for variables of the function around a directive

#define REX_COUNT count
#define REX_NESTED REX_COUNT
#define REX_LIST list
#define REX_SUM sum
#define REX_LAST last
#define REX_INDEX index

static int rex_shared(void) {
  int count = 3;
  int list[3] = {1, 2, 3};
#pragma omp parallel num_threads(1)
  {
    REX_COUNT += 2;
    REX_LIST[1] = REX_COUNT + REX_NESTED * 10;
  }
  return count + list[1] * 10;
}

static int rex_private(void) {
  int count = 3;
  int list[3] = {1, 2, 3};
  int result = 0;
#pragma omp parallel num_threads(1) private(count) firstprivate(list)
  {
    REX_COUNT = 5;
    REX_LIST[1] += REX_COUNT;
    result = REX_LIST[1];
  }
  return count + list[1] * 10 + result * 100;
}

static int rex_loop(void) {
  int sum = 0;
  int last = 0;
  int index;
#pragma omp parallel for num_threads(2) reduction(+ : sum) lastprivate(last)
  for (index = 0; index < 10; index++) {
    REX_SUM += REX_INDEX;
    REX_LAST = REX_INDEX * 2;
  }
  return sum + last * 100;
}

static int rex_task(int count) {
  int sum = 1;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(sum)
  REX_SUM += REX_COUNT;
  return sum;
}

int main(void) {
  return rex_shared() != 5 + 550 || rex_private() != 3 + 20 + 700 ||
         rex_loop() != 45 + 1800 || rex_task(6) != 7;
}
