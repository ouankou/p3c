// Outlined code that needs the bounds of arrays without a written size

typedef const int open_numbers[];
template <typename T> using list = T[];

static int twice(int value) { return 2 * value; }
static int thrice(int value) { return 3 * value; }

int main() {
  int values[] = {1, 2, 3};
  const char text[] = "text";
  open_numbers numbers = {4, 5}, others = {6, 7};
  list<int> own = {1, 2}, same = {3, 4};
  int grid[][2] = {{1, 2}, {3, 4}, {5}};
  int (*table[])(int argument) = {twice, thrice};
  static double kept[] = {0.5, 1.5}, *position = kept;
  int sum = 0;
#pragma rose_outline
  {
    for (int value : values)
      sum += value;
    for (const char &letter : text)
      sum += letter == 't';
    for (int number : numbers)
      sum += number;
    for (int number : others)
      sum += number;
    for (int &number : own)
      sum += ++number * sizeof same / sizeof *same;
    for (int number : same)
      sum += number;
    for (auto &row : grid)
      sum += row[1] + sizeof row / sizeof *row;
    for (auto *function : table)
      sum += function(10);
    for (double number : kept)
      sum += number == *position;
    sum += 100 * (sizeof values / sizeof *values);
  }
  return sum != 6 + 2 + 9 + 13 + 10 + 7 + 12 + 50 + 1 + 300;
}
