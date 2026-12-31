// Template arguments and types use macros whose names mean something only in a
// part of the file.
#include <cstdio>
#include <type_traits>

#define COUNT 4

template <int N> struct Box {
  int items[N];
  static constexpr int count = N;
  int size() const { return N; }
};

template <typename T> int arguments(T start) {
#define STEP 5
  Box<COUNT> outer{};
  int total = 0;
#pragma omp parallel for reduction(+ : total)
  for (int i = 0; i < COUNT; ++i) {
    Box<STEP + COUNT> inner{};
    inner.items[STEP] = i;
    auto add = [&](int k = STEP) { return k + COUNT; };
    total += Box<STEP>::count + inner.items[5] + add() + outer.count +
             static_cast<int>(start);
  }
#undef STEP
  return total;
}

#undef COUNT
#define COUNT 6

struct Item {
#define WIDTH 6
  int data[WIDTH];
  int sum() {
    int total = 0;
#pragma omp parallel for reduction(+ : total)
    for (int i = 0; i < WIDTH; ++i)
      total += data[i] + WIDTH + static_cast<int>(sizeof(int[WIDTH]));
    return total;
  }
#undef WIDTH
};

int types() {
  Box<COUNT> box;
  int total = 0;
#pragma omp parallel for
  for (int i = 0; i < COUNT; ++i)
    box.items[i] = i;
#pragma omp parallel for reduction(+ : total)
  for (int i = 0; i < box.size(); ++i) {
    Box<COUNT / 2> half{};
    decltype(half.items[COUNT - 5]) first = half.items[COUNT - 5];
    first = box.items[i];
    std::integral_constant<int, COUNT> constant;
    auto add = [&](int x) { return x + COUNT + constant.value; };
    total += add(half.items[1]) + half.size();
  }
  return total;
}

#undef COUNT
#define COUNT 3

int main() {
  Item item{{1, 2, 3, 4, 5, 6}};
  std::printf("%d %d %d %d\n", arguments(1.5), item.sum(), types(), COUNT);
}
