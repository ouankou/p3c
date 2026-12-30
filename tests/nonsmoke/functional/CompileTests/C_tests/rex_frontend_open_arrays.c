/* Arrays that get their bounds from initializers */

#define COUNT(array) (sizeof(array) / sizeof *(array))

typedef int open_numbers[];

struct {
  int a, b;
} unnamed_items[] = {{1, 2}, {3, 4}};

static int twice(int value) { return 2 * value; }
int (*table[])(int argument) = {twice, twice};

open_numbers numbers = {1, 2, 3, 4}, others = {[7] = 1};
const open_numbers fixed = {1, 2}, same = {3, 4};
int first[] = {1, 2}, plain = 3, second[] = {[4] = 5, 6}, *pointer = second;
char text[] = {"abc"}, letters[] = {'a', 'b'};
static struct item {
  int a, b[2];
} items[] = {[1] = {1, {2, 3}}, [3].b[1] = 7};
extern int announced[];
int announced[] = {1, 2, 3};
int grid[][3] = {{1, 2, 3}, {4}};
__typeof__(int[]) of_type = {1, 2, 3, 4, 5};

static int last(int *values, int count) { return values[count - 1]; }

int main(void) {
  int failures = 0;
  failures += COUNT(unnamed_items) != 2 || COUNT(table) != 2;
  failures += COUNT(numbers) != 4 || COUNT(others) != 8 || COUNT(fixed) != 2;
  failures += COUNT(same) != 2 || same[1] != 4;
  failures += COUNT(first) != 2 || COUNT(second) != 6 || pointer[4] != 5;
  failures += COUNT(text) != 4 || COUNT(letters) != 2 || COUNT(items) != 4;
  failures += COUNT(announced) != 3 || COUNT(grid) != 2 || COUNT(of_type) != 5;

  int local[] = {1, 2, 3};
  static const int kept[] = {9, 8};
  enum { low, high } marks[] = {low, high, high};
  open_numbers here = {3, 2, 1}, there = {1, 2, 3};
  static open_numbers stay = {1, 2}, remain = {3, 4};
  __typeof__(int[]) left = {1, 2}, right = {3, 4};
  failures += COUNT(local) != 3 || COUNT(kept) != 2;
  failures += COUNT(marks) != 3 || COUNT(here) != 3;
  failures += COUNT(there) != 3 || COUNT(stay) != 2 || remain[1] != 4;
  failures += COUNT(left) != 2 || COUNT(right) != 2;
  failures += last((int[]){1, 2, 3}, 3) + last((open_numbers){4, 5}, 2) != 8;
  int (*address)[3] = &local;
  failures += (*address)[2] != 3;
  for (int steps[] = {1, 2}, i = 0; i < 2; ++i)
    failures += steps[i] != i + 1;
  return failures;
}
