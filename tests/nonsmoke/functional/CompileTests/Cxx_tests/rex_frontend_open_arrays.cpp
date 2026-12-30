// Arrays that get their bounds from initializers

typedef int open_numbers[];
using open_words = const char *const[];

struct {
  int a, b;
} unnamed_items[] = {{1, 2}, {3, 4}};

static int twice(int value) { return 2 * value; }
static int thrice(int value) { return 3 * value; }
int (*table[])(int argument) = {twice, thrice, twice};

open_numbers numbers = {1, 2, 3, 4};
open_numbers one = {1}, two = {1, 2};
open_numbers three = {1, 2, 3}, four = {1, 2, 3, 4}, again = {3, 2, 1};
constexpr open_numbers fixed_one = {1, 2}, fixed_two = {3, 4};
open_words words = {"a", "b"};
int(parenthesized[]) = {5, 6};
int first[] = {1, 2}, plain = 3, second[] = {4, 5, 6}, *pointer = second;
char text[] = {"abc"}, letters[] = {'a', 'b'};
constexpr const char *constants[] = {"x", "yy"};
extern int announced[];
int announced[] = {1, 2, 3};
alignas(16) float aligned[] = {1, 2};
thread_local int own[] = {1, 2};
decltype(first[0] + 1) deduced[] = {1, 2, 3};

struct Members {
  static const int outside[];
  static inline int inside[] = {1, 2, 3};
  static constexpr char text[] = "static";
  static int grid[][2];
};
const int Members::outside[] = {1, 2, 3, 4, 5};
int Members::grid[][2] = {{1, 2}, {3}};

template <typename T> struct Holder {
  static T values[];
  static constexpr T fixed[] = {T(1), T(2), T(3)};
};
template <typename T> T Holder<T>::values[] = {T(1), T(2)};
template <typename T> const T listed[] = {T(1), T(2), T(3)};
template <> const char listed<char>[] = "special";

template <typename T, int... Ns> static int sum() {
  T all[] = {Ns...};
  int result = 0;
  for (T value : all)
    result += value;
  return result;
}

template <typename T> using list = T[];
template <typename T> using fixed_list = const list<T>;
template <typename T> using first_of = list<T>;
template <typename T> struct Lists {
  typedef T values[];
  using others = T[];
};
typedef list<int> int_list;
list<int> listed_one = {1, 2}, listed_two = {3, 4};
const Lists<int>::values member_one = {1, 2}, member_two = {3, 4};

static int add_second(list<int> numbers, Lists<int>::values others) {
  return numbers[1] + others[1];
}

template <typename T> static int aliases() {
  list<T> own = {1, 2}, same = {3, 4};
  list<int> numbers = {5, 6}, others = {7, 8};
  return own[1] + same[1] + numbers[1] + others[1] + sizeof(others) / sizeof(T);
}

struct Point {
  int x, y;
  Point(int x, int y = 1) : x(x), y(y) {}
};

template <class T, unsigned N> constexpr unsigned count(T (&)[N]) { return N; }

int main() {
  int failures = 0;
  failures += count(unnamed_items) != 2 || count(table) != 3;
  failures += count(numbers) != 4 || count(one) != 1 || count(two) != 2;
  failures += count(three) != 3 || count(four) != 4 || count(again) != 3;
  failures += count(fixed_one) != 2 || fixed_two[1] != 4;
  failures += count(words) != 2 || count(parenthesized) != 2;
  failures += count(first) != 2 || count(second) != 3 || *pointer != 4;
  failures += count(text) != 4 || count(letters) != 2;
  failures += count(constants) != 2 || count(announced) != 3;
  failures += count(aligned) != 2 || count(own) != 2 || count(deduced) != 3;
  failures += count(Members::outside) != 5 || count(Members::inside) != 3;
  failures += count(Members::text) != 7 || count(Members::grid) != 2;
  failures += count(Holder<long>::values) != 2;
  failures += count(Holder<short>::fixed) != 3;
  failures += count(listed<int>) != 3 || count(listed<char>) != 8;
  failures += sum<int, 1, 2, 3, 4>() != 10;

  failures += count(listed_one) != 2 || count(listed_two) != 2;
  failures += count(member_one) != 2 || member_two[1] != 4;
  failures += add_second(listed_one, listed_two) != 6;
  failures += aliases<int>() != 22;
  int_list here = {1, 2}, there = {3, 4};
  fixed_list<int> kept_here = {5, 6}, kept_there = {7, 8};
  constexpr first_of<int> constant_here = {1}, constant_there = {2};
  Lists<char>::others word = {'a', 'b'}, sign = {'c', 'd'};
  failures += count(here) + count(there) + count(word) + count(sign) != 8;
  failures += kept_here[1] + kept_there[1] != 14;
  failures += count(constant_here) + constant_there[0] != 3;
  for (list<int> steps = {1, 2}, ends = {1, 2}; steps[0] < 2; ++steps[0])
    failures += count(steps) != count(ends);

  int local[] = {1, 2, 3};
  const Point points[] = {Point(1), Point(2, 3), 4};
  static const int kept[] = {9, 8};
  enum { low, high } marks[] = {low, high, high};
  struct inner {
    int value;
  } inners[] = {{1}, {2}};
  auto by_value = [local, points] { return local[2] + points[2].x; };
  failures += by_value() != 7;
  auto by_reference = [&local, &marks] { return count(local) + count(marks); };
  failures += by_reference() != 6;
  auto everything = [=] { return local[0] + inners[1].value + kept[1]; };
  failures += everything() != 11;
  int (&reference)[3] = local;
  int (*address)[3] = &local;
  failures += reference[1] + (*address)[2] != 5;
  for (int steps[] = {1, 2}, i = 0; i < 2; ++i)
    failures += steps[i] != i + 1;
  if (int found[] = {1, 2}; found[1] != 2)
    ++failures;
  return failures;
}
