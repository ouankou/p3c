// The outlined functions of a C file are in a file of their own. Both files
// have to use the same static variables, also those of static functions.
#include <omp.h>
#include <stdio.h>
#include <unistd.h>

static int counter;
static int counter;
static const int limit = 100;
static int table[] = {1, 2, 3, 4}, scale = 7;
static double sums[8];
static int mine;
#pragma omp threadprivate(mine)

static struct point {
  int x, y;
} corner = {1, 2}, *selected = &corner;

static void bump(int by);
static int next_id(void) {
  static int id = 40;
  return ++id;
}
static inline int plus(int a, int b) { return a + b; }
static void bump(int by) { counter += by; }
static int chain(void) { return next_id(); }
static int apply(int (*function)(int), int x) { return function(x); }
static int scaled(int x) { return scale * x; }

static int regions(void) {
  static int calls;
#pragma omp parallel num_threads(4)
#pragma omp atomic
  calls++;
  return calls;
}

static int sum(void) {
  int result = 0;
#pragma omp parallel for reduction(+ : result)
  for (int i = 0; i < limit; i++) {
#pragma omp atomic
    counter++;
    result += plus(i, table[i % 4]);
  }
  return result;
}

static int locked;

static void add_locked(void) {
#pragma omp critical
  {
    int old = locked;
    usleep(20);
    locked = old + 1;
  }
}

static void test_variables(void) {
  printf("sum %d\n", sum());
  printf("counter %d\n", counter);
#pragma omp parallel num_threads(4)
  {
#pragma omp single
    {
      bump(5);
      table[1] = (int)(sizeof(table) / sizeof(table[0]));
      scale = 3;
      selected->y = 9;
    }
#pragma omp critical(ids)
    sums[omp_get_thread_num()] = chain();
  }
  printf("bump %d table %d corner %d\n", counter, table[1], corner.y);
  printf("next %d sums %g\n", chain(), sums[0] + sums[1] + sums[2] + sums[3]);
}

static void test_threadprivate(void) {
  int same = 0;
#pragma omp parallel num_threads(4)
  mine = omp_get_thread_num() + 10;
  printf("mine %d\n", mine);
#pragma omp parallel num_threads(4) reduction(+ : same)
  same += mine == omp_get_thread_num() + 10;
  printf("same %d\n", same);
}

static void test_functions(void) {
  int (*function)(int) = scaled;
  int equal = 0;
  int result = 0;
#pragma omp parallel num_threads(1) reduction(+ : equal, result)
  {
    equal += function == scaled;
    result += apply(scaled, 5);
  }
  printf("equal %d result %d\n", equal, result);
  int calls = regions();
#pragma omp parallel num_threads(1)
  calls += regions();
  printf("calls %d\n", calls);
}

static void test_locks(void) {
#pragma omp parallel num_threads(4)
  for (int i = 0; i < 200; i++) {
    if (i % 2) {
      add_locked();
    } else {
#pragma omp critical
      {
        int old = locked;
        usleep(20);
        locked = old + 1;
      }
    }
  }
  printf("locked %d\n", locked);
}

// Declarations of variables and functions together
static int ticks, ticks_after(void), bound = 4;
static struct item {
  int value;
} *find(int), first, second = { 4 };
static struct part {
  int size;
} whole = {3}, *make(void), *last;
enum color { red = 1, blue } mix(enum color), paint = red;
int result, add_all(void);

static int ticks_after(void) { return ticks + 1; }
static struct item *find(int i) { return i ? &second : &first; }
static struct part *make(void) { return &whole; }
enum color mix(enum color c) { return c == red ? blue : red; }
int add_all(void) { return result + first.value + second.value; }

static int entered(void), left_over(int count);
static int visits(void), (*visitor)(void) = entered;
void declared_together(void) {
#pragma omp parallel num_threads(3)
  {
#pragma omp atomic
    ticks++;
#pragma omp single
    {
      bound++;
      find(0)->value = 7;
      first.value += second.value++;
      last = make();
      last->size++;
      paint = mix(paint);
      result = bound;
    }
  }
  printf("together %d %d %d %d", ticks, ticks_after(), bound, first.value);
  printf(" %d %d %d %d\n", second.value, whole.size, paint, add_all());
  int calls = 0;
#pragma omp parallel num_threads(3) reduction(+ : calls)
#pragma omp single
  {
    calls = entered();
    calls += left_over(5) + visits();
  }
  printf("prototypes %d %d", calls, entered());
  printf(" %d %d %d\n", left_over(1), visits(), visitor());
}
static int entered(void) {
  static int count;
  return ++count;
}
static int left_over(int count) {
  static int rest = 100;
  return rest -= count;
}
static int visits(void) {
  static int count = 20;
  return count += entered();
}

// The value of a constant can be in both files, but not its object.
static const int zero = 0;
static const int *current = &zero;
static const int primes[] = {2, 3, 5, 7};
static const struct point origin = {0, 0}, unit = {1, 1};
static const struct {
  const struct point *from, *to;
} edge = {&origin, &unit};
static const char *const names[] = {"first", "second"};
static const int *local_constant(void) {
  static const int value = 9;
  return &value;
}

static void constants(void) {
  const int *second = primes + 1, *y = &unit.y, *local = local_constant();
  const struct point *to = edge.to;
  const char *name = names[1];
  int equal = 0, value = 0;
#pragma omp parallel num_threads(2) reduction(+ : equal, value)
  {
    equal += current == &zero;
    equal += second == &primes[1];
    equal += primes + 1 == second;
    equal += y == &unit.y;
    equal += to == edge.to && to == &unit;
    equal += name == names[1];
    equal += local == local_constant();
    value += zero + primes[3] + unit.x + origin.y + (int)sizeof(primes) +
             *local_constant() + names[0][1];
  }
  printf("constants %d %d\n", equal, value);
}

int main(void) {
  test_variables();
  test_threadprivate();
  test_functions();
  test_locks();
  declared_together();
  constants();
  return 0;
}
