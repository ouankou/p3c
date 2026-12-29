// constexpr makes an array const, and the source can say const for its
// elements, too.  Each declarator of a group has its own type.
constexpr int counted[] = {1, 2, 3};
constexpr const int constant[] = {4, 5};
constexpr const int bounded[2] = {6, 7};
constexpr int const grid[][2] = {{8, 9}, {10, 11}};
constexpr int first[2] = {12, 13}, second[] = {14}, third = 15;
constexpr int one[] = {16}, two[] = {17, 18};
constexpr const char *names[] = {"zero", "one"};
constexpr char *const pointers[] = {nullptr};
constexpr char text[] = "text";

typedef const int fixed;
typedef int row[];
constexpr fixed aliased[] = {19}, single = 20;
constexpr row rows = {21, 22};
constexpr const row constant_rows = {23};
constexpr struct {
  int member;
} records[] = {{24}, {25}};

struct holder {
  static constexpr int counted[] = {26, 27};
  static constexpr const int constant[] = {28};
};
template <typename T> struct cell {
  static constexpr T counted[] = {29, 30};
  static constexpr const T constant[] = {31};
};
template <typename T> constexpr T variable[] = {32, 33};
template <> constexpr const char *variable<const char *>[] = {"32"};

template <typename T> int kind(T &) { return 1; }
template <typename T> int kind(const T &) { return 2; }

static_assert(sizeof(counted) == 3 * sizeof(int), "elements");
static_assert(sizeof(second) == sizeof(int), "elements");
static_assert(sizeof(rows) == 2 * sizeof(int), "elements");
static_assert(sizeof(text) == 5, "elements");

int main() {
  constexpr int local[] = {34}, other[] = {35, 36};
  static constexpr const int permanent[] = {37};
  const int *pointer = counted;
  const int (&reference)[2] = other;
  if (kind(counted[0]) != 2 || kind(grid[1][1]) != 2 || kind(names[0]) != 2 ||
      kind(records[0].member) != 2 || kind(local[0]) != 2)
    return 1;
  if (pointer[2] + reference[1] + permanent[0] + second[0] + two[1] != 108)
    return 2;
  if (names[1][0] != 'o' || pointers[0] != nullptr || constant[1] != 5 ||
      bounded[1] != 7 || aliased[0] + single != 39 || constant_rows[0] != 23)
    return 3;
  if (holder::counted[1] + holder::constant[0] + cell<long>::counted[0] +
          cell<long>::constant[0] + variable<int>[1] !=
      148)
    return 4;
  return variable<const char *>[0][1] == '2' && one[0] == 16 && third == 15 &&
                 first[1] == 13
             ? 0
             : 5;
}
