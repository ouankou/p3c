// The definition of later<int> is needed at the friend declaration that names
// it.  Its members use declarations that share their specifiers with others
// and that the source writes in between.

namespace lib {
template <typename T> struct later;
template <typename T> struct user {
  friend struct later<T>;
};
template <> struct user<int> {
  friend struct later<int>;
  later<int> make();
};
} // namespace lib

namespace lib {
int first = 1, second = 2, third = 3;
static const int low = 10, high = 20;
extern int outside, away;
typedef int number, *pointer;
typedef struct part {
  int value;
} part, *part_pointer;
struct corner {
  int value;
} left = {100}, right = {200};
enum color { red, green } tint = green, *tint_address = &tint;
int once(int), twice(int);
int (*action)(int) = twice, amount = 4;
} // namespace lib

namespace lib {
template <> struct later<int> {
  int variables() { return second + high + outside; }
  int types() {
    number n = 5;
    pointer p = &n;
    part q = {7};
    part_pointer r = &q;
    return *p + r->value;
  }
  int objects() { return right.value + *tint_address; }
  int functions() { return once(1) + action(amount); }
};
inline later<int> user<int>::make() { return later<int>(); }
int outside = 30, away = 40;
int once(int x) { return x; }
int twice(int x) { return 2 * x; }
} // namespace lib

int main() {
  lib::later<int> value = lib::user<int>().make();
  if (value.variables() != 52 || value.types() != 12)
    return 1;
  return value.objects() == 201 && value.functions() == 9 ? 0 : 2;
}
