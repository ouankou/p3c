// Outlined code that uses constexpr variables: each of them is const.

struct Pair {
  int first, second;
};
typedef int Three[3];

static int second(const int *values) { return values[1]; }

template <typename T> static T count(int size) {
  constexpr T first = 1, list[] = {2, 3};
  constexpr T *none = nullptr;
  T sum = 0;
#pragma rose_outline
  {
    for (int i = 0; i < size; i++)
      sum += list[i] + first;
    const T *place = none == nullptr ? &first : list;
    sum += *place;
  }
  return sum;
}

int main() {
  constexpr int list[] = {1, 2, 3}, one = 1;
  constexpr int bounded[2] = {4, 5};
  constexpr int grid[][2] = {{1, 2}, {3, 4}};
  constexpr Three three = {6, 7, 8};
  constexpr Pair pair{9, 10};
  constexpr Pair pairs[] = {{11, 12}};
  constexpr const char *word = "word";
  constexpr int (*function)(const int *values) = second;
  constexpr auto deduced = 2.5;
  static constexpr int kept[] = {13, 14};
  int sum = 0;
#pragma rose_outline
  {
    for (int value : list)
      sum += value;
    const int *address = list;
    const int &bound = one;
    const Pair &both = pair;
    sum += second(address) + second(bounded) + second(three) + second(kept);
    sum += bound + both.second + pairs[0].second + function(grid[1]);
    sum += (word[1] == 'o') + int(2 * deduced);
  }
  return sum != 6 + 28 + 27 + 6 || count<int>(2) != 8 || count<double>(1) != 4;
}
