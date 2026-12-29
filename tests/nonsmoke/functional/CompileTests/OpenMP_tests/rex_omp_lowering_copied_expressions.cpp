// The file for the device is a copy of the source file, with all of its
// expressions.
#include <cstddef>
#include <cstdio>

// Default arguments belong to the first declaration of a function.
static int base(int value = 3);
static int base(int value) { return value + 1; }
template <typename T, int N = 2> int scaled(T value = T(), int count = N);
template <typename T, int N> int scaled(T value, int count) {
  return value + count * base();
}
static int apply(int (*function)(int), const int *values = nullptr) {
  return function(values != nullptr ? *values : 5);
}

struct arena {
  alignas(8) char bytes[64];
};
void *operator new(std::size_t, arena &place, int offset = 8) {
  return place.bytes + offset;
}
struct point {
  int x, y;
  point(int x = 4, int y = base()) : x(x), y(y) {}
  int sum(int scale = 2) const { return scale * (x + y); }
};
static int placed() {
  arena place;
  point *created = new (place) point(6);
  int offset = int(reinterpret_cast<char *>(created) - place.bytes);
  return created->sum() + offset;
}

// The types of these variables name functions and variables.
static decltype(base()) first = base(1);
static decltype(apply(base, nullptr)) second = apply(base);
static __typeof__(point(first)) third(first);
static const decltype(third.sum()) fourth = third.sum(3);

int main() {
  int result = 0;
#pragma omp target map(tofrom : result)
  result = 1;
  point corner;
  std::printf("%d %d %d\n", result, base(), scaled<int>());
  std::printf("%d %d %d\n", scaled<char, 5>('a'), apply(base), placed());
  std::printf("%d %d %d\n", corner.sum(), corner.sum(1), point(1).y);
  std::printf("%d %d %d %d\n", first, second, third.sum(), fourth);
}
