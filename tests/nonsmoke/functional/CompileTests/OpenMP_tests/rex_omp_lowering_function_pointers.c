// Regions that use, copy and capture pointers to functions
#include <stdio.h>

static int one(int x) { return x + 1; }
static int two(int x) { return x + 2; }
int three(int x) { return x + 3; }

int (*callback)(int value) = one;
static int (*hidden[2])(int value) = {one, three};
struct holder {
  int (*call)(int value);
} global_holder = {two};
typedef int (*handler)(int);

static int file_scope(void) {
  int total = 0;
#pragma omp parallel num_threads(4) reduction(+ : total)
  total += callback(1) + global_holder.call(2) + hidden[1](3);
  return total;
}

static int captured(int (*parameter)(int), int (*table[])(int), int n) {
  int (*function)(int) = one;
  int (*list[2])(int) = {one, two};
  int (*(*nested)(void))(int) = 0;
  handler named = three;
  struct holder local_holder = {two};
  int total = 0;
#pragma omp parallel num_threads(2) firstprivate(function) shared(list)        \
    reduction(+ : total)
  {
    total += function(1) + parameter(1) + table[1](1) + list[0](n);
    total += local_holder.call(1) + named(1) + (nested == 0);
    total += (function == one) + (*function)(4);
    function = two;
    total += function(1);
  }
#pragma omp parallel num_threads(2) private(function)
  {
    function = list[1];
#pragma omp single
    {
#pragma omp task firstprivate(function) shared(total)
      total += function(2);
#pragma omp task firstprivate(list)
      list[0] = 0;
#pragma omp taskwait
      list[0] = list[1];
    }
  }
#pragma omp parallel for lastprivate(function) reduction(+ : total)
  for (int i = 0; i < 4; i++) {
    function = i == 3 ? one : two;
    total += function(0);
  }
  return total * 100 + function(1) + list[0](1);
}

// Pointers to functions whose parameters have types of the program
struct record {
  int a;
};
struct table {
  int (*function)(struct record *);
  struct record record;
};
typedef struct record *(*chooser)(struct record *, const struct record *, int);
enum kind { small = 1, large };
static int use(struct record *record) { return record->a; }
static struct record *choose(struct record *first, const struct record *second,
                             int which) {
  return which ? first : (struct record *)second;
}
static int by_kind(enum kind kind, struct table table) {
  return kind * table.record.a;
}
static int named_types(int (*parameter)(struct record *)) {
  chooser chosen = choose;
  int (*local)(enum kind, struct table) = by_kind;
  struct record first = {1}, second = {2};
  struct table table = {use, {5}};
  int result = 0;
#pragma omp parallel num_threads(2)                                            \
    shared(result, chosen, local, first, second, table, parameter)
#pragma omp single
  result = chosen(&first, &second, 0)->a * 1000 + local(large, table) * 10 +
           parameter(&second) + table.function(&table.record);
  return result;
}

int main(void) {
  int (*table[])(int) = {one, two};
  printf("%d\n", file_scope());
  printf("%d\n", captured(two, table, 3));
  printf("%d\n", named_types(use));
  return 0;
}
