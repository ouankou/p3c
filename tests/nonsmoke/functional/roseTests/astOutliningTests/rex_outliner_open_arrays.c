/* Outlined code that needs the bounds of arrays without a written size */

typedef const int open_numbers[];

static int twice(int value) { return 2 * value; }

int main(void) {
  int values[] = {1, 2, 3};
  char text[] = "text";
  open_numbers numbers = {4, 5};
  int grid[][2] = {{1, 2}, {3, 4}, {5}};
  int (*table[])(int argument) = {twice, twice};
  static double kept[] = {[3] = 0.5}, *position = kept;
  int sum = 0;
#pragma rose_outline
  {
    int copy[] = {7, 8, 9};
    sum += sizeof values / sizeof *values;
    sum += sizeof text;
    sum += 10 * (sizeof numbers / sizeof *numbers);
    sum += 100 * (sizeof grid / sizeof *grid);
    sum += sizeof table / sizeof *table;
    sum += (int)(sizeof kept / sizeof *kept);
    sum += values[2] + text[0] + numbers[1] + grid[2][0] + table[1](6);
    sum += copy[2] + (position[3] == kept[3]);
  }
  return sum != 3 + 5 + 20 + 300 + 2 + 4 + 3 + 't' + 5 + 5 + 12 + 9 + 1;
}
