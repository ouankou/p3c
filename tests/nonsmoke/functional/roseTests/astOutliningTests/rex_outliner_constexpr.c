/* Outlined code that uses constexpr variables: each of them is const. */

struct pair {
  int first, second;
};
typedef int three[3];

static int second(const int *values) { return values[1]; }

int main(void) {
  constexpr int list[] = {1, 2, 3}, one = 1;
  constexpr int bounded[2] = {4, 5};
  constexpr int grid[][2] = {{1, 2}, {3, 4}};
  constexpr three named = {6, 7, 8};
  constexpr struct pair both = {9, 10};
  constexpr auto deduced = 2.5;
  static constexpr int kept[] = {13, 14};
  int sum = 0;
#pragma rose_outline
  {
    const int *address = list, *bound = &one;
    const struct pair *place = &both;
    sum += address[0] + second(list) + sizeof list / sizeof *list;
    sum += second(bounded) + second(grid[1]) + second(named) + second(kept);
    sum += *bound + place->second + (int)(2 * deduced);
  }
  return sum != 6 + 30 + 16;
}
