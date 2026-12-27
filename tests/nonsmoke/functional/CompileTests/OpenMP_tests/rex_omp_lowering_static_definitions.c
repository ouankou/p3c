// The definitions that the file of the outlined functions can share with its
// source file: arrays without a written bound, unnamed types, static functions
// that call each other, and functions declared before their definition.
#include <omp.h>
#include <stdio.h>

int visible_counter = 1;
static char text[] = "abc";
static const char *const names[] = {"zero", "one"};
static const int sizes[] = {3, 4, 5};
static const int *cursor = sizes;
typedef int numbers[];
static numbers list = {[3] = 4, 5};
const numbers visible_list = {1, 2, 3};
extern const numbers visible_list;
volatile int visible_grid[][2] = {{1}, {2}};
static int grid[][2] = {{1, 2}, {3}};
static volatile const int fixed = 6;
enum { width = 3 };
static struct {
  int a, b;
} unnamed = {1, 2};
static union number {
  int i;
  float f;
} shared_union;

static int used(void);
static int twice(int x);
static int unused_function(void) {
  static int n;
  return ++n;
}
int visible(void) {
  static int n;
  return ++n;
}
inline static int fast(int x) { return x * sizes[1]; }
static int recursive(int n) {
  static int depth;
  depth++;
  return n ? recursive(n - 1) : depth;
}
static int even(int n);
static int odd(int n) {
  static int calls;
  calls++;
  return n ? even(n - 1) : calls;
}
static int even(int n) { return n ? odd(n - 1) : 0; }
static int old_style(a, b)
int a;
int b;
{
  static int s;
  s += a;
  return s + b;
}
static int block_scope(void) {
  extern int visible(void);
  extern int visible_counter;
  return visible() + visible_counter;
}
static int variadic(int n, ...) {
  static int seen;
  seen += n;
  return seen;
}
static _Thread_local int of_thread = 5;
static int (*const functions[])(int) = {twice, fast};
static int twice(int x) { return 2 * x; }
static int used(void) {
  static int s = 1;
  return s *= 2;
}

static void local_statics(void) {
  extern int visible_counter;
  static int inner[2] = {1, 2};
#pragma omp parallel num_threads(2)
#pragma omp critical
  {
    inner[omp_get_thread_num()]++;
    visible_counter++;
    list[0]++;
    unnamed.a++;
    shared_union.i++;
  }
  printf("inner %d %d counter %d\n", inner[0], inner[1], visible_counter);
}

static void call_functions(const char *where) {
  int result = used();
  printf("%s: used %d", where, result);
  result = recursive(3);
  printf(" recursive %d", result);
  result = odd(4);
  printf(" odd %d even %d", result, even(3));
  result = old_style(1, 2);
  printf(" old %d variadic %d", result, variadic(3, 4));
  result = block_scope();
  printf(" block %d visible %d\n", result, visible());
}

int main(void) {
  call_functions("main");
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    text[0] = 'x';
    cursor++;
    grid[1][1] = sizeof(grid) / sizeof(grid[0]);
    of_thread++;
    printf("sizes %d %d %d\n", (int)sizeof(text),
           (int)(sizeof(list) / sizeof(int)),
           (int)(sizeof(names) / sizeof(*names)));
    printf("visible %d %d %d\n", (int)sizeof(visible_list),
           (int)sizeof(visible_grid), visible_list[1] + visible_grid[1][0]);
    printf("constants %d %s\n", fixed + width, names[1]);
    printf("functions %d %d %d %d\n", functions[0](4), functions[1](4),
           functions[0] == twice, fast(2));
    int result = used();
    printf("used %d", result);
    result = recursive(1);
    printf(" recursive %d", result);
    result = odd(2);
    printf(" odd %d even %d", result, even(1));
    result = old_style(1, 2);
    printf(" old %d variadic %d", result, variadic(3, 4));
    result = block_scope();
    printf(" block %d visible %d\n", result, visible());
  }
  local_statics();
  local_statics();
  call_functions("main");
  printf("%s %d %d %d %d %d\n", text, *cursor, list[0], grid[1][1], unnamed.a,
         shared_union.i);
  return 0;
}
