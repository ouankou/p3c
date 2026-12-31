// Address spaces are part of the types.  If a declaration lost one, the
// comparisons at its end would fail to compile.
#define SPACE(number) __attribute__((address_space(number)))

template <typename T, typename U> struct same {
  static constexpr bool value = false;
};
template <typename T> struct same<T, T> {
  static constexpr bool value = true;
};

int SPACE(1) * first;
SPACE(2) const int *second;
int *SPACE(1) * outer;
typedef float SPACE(1) * float_pointer;
using number = int SPACE(3);
extern int SPACE(1) table[2];

static_assert(!same<decltype(first), int *>::value, "");
static_assert(!same<decltype(second), const int *>::value, "");
static_assert(same<decltype(second), const int SPACE(2) *>::value, "");
static_assert(!same<decltype(outer), int **>::value, "");
static_assert(!same<decltype(outer), int SPACE(1) **>::value, "");
static_assert(!same<float_pointer, float *>::value, "");
static_assert(same<number *, SPACE(3) int *>::value, "");
static_assert(same<decltype(&table[0]), int SPACE(1) *>::value, "");

struct item {
  int SPACE(1) * member;
  static int SPACE(2) * shared(int SPACE(2) * pointer) { return pointer; }
  int read() const { return *member; }
};
static_assert(!same<decltype(item::member), int *>::value, "");

int choose(int *) { return 1; }
int choose(int SPACE(1) *) { return 2; }
int choose(int SPACE(2) *) { return 3; }

template <typename T> int kind(T *) { return 0; }
template <typename T> int kind(T SPACE(1) *) { return 1; }
template <typename T> T load(T SPACE(1) * pointer) { return *pointer; }

int sum(int SPACE(1) * values, int count) {
  int result = 0;
  for (int SPACE(1) *value = values; value != values + count; ++value)
    result += *value;
  return result;
}

int main() {
  int values[3] = {1, 2, 3};
  first = (int SPACE(1) *)values;
  second = (const int SPACE(2) *)(values + 1);
  int SPACE(2) *local = (SPACE(2) int *)&values[2];
  item one = {first};
  if (choose(values) != 1 || choose(first) != 2 || choose(local) != 3)
    return 1;
  if (kind(values) != 0 || kind(first) != 1 || load(first) != 1)
    return 2;
  if (*second != 2 || *item::shared(local) != 3 || one.read() != 1)
    return 3;
  return sum(first, 3) == 6 ? 0 : 4;
}
