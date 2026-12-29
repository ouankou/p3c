// The arrays of C23 programs: constexpr makes them const, and `restrict` in
// the brackets belongs to parameters only.
constexpr int counted[] = {1, 2, 3};
constexpr const int constant[] = {4, 5};
constexpr int grid[][2] = {{6, 7}, {8, 9}}, single = 10;
constexpr char text[] = "text";
typedef int row[];
constexpr row rows = {11, 12};
const row constant_rows = {13, 14};
constexpr struct {
  int member;
} records[] = {{15}, {16}};

static int sum(int count, const int values[restrict]) {
  int result = 0;
  for (int i = 0; i < count; ++i)
    result += values[i];
  return result;
}
static int last(const row values, int (*pointer)[2]) {
  return values[1] + (*pointer)[1];
}

#define KIND(x) _Generic(&(x), int *: 1, const int *: 2, default: 3)

int main(void) {
  constexpr int local[] = {17, 18}, other[2] = {19, 20};
  static constexpr int permanent[] = {21};
  int values[2] = {22, 23};
  static_assert(sizeof(counted) == 3 * sizeof(int));
  static_assert(sizeof(local) == 2 * sizeof(int));
  static_assert(sizeof(text) == 5);
  if (KIND(counted[0]) != 2 || KIND(grid[1][1]) != 2 || KIND(local[0]) != 2 ||
      KIND(records[1].member) != 2)
    return 1;
  if (sum(3, counted) != 6 || sum(2, rows) != 23 || sum(1, permanent) != 21)
    return 2;
  if (last(constant_rows, &values) != 37)
    return 3;
  return constant[1] + grid[1][0] + single + other[1] == 43 ? 0 : 4;
}
