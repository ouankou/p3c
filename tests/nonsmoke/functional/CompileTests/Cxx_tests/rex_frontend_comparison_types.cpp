// Comparisons and "!" whose type isn't bool. The type of every returned
// expression is the one of the function.

#include <compare>

typedef int Integers __attribute__((vector_size(16)));
typedef float Floats __attribute__((vector_size(16)));

Integers equal(Integers first, Integers second) { return first == second; }
Integers differ(Integers first, Integers second) { return first != second; }
Integers less(Floats first, Floats second) { return first < second; }
Integers less_or_equal(Floats first, Floats second) { return first <= second; }
Integers greater(Integers first, Integers second) { return first > second; }
Integers greater_or_equal(Integers first, Integers second) {
  return first >= second;
}
Integers negated(Integers value) { return !value; }
Integers negated_order(Floats first, Floats second) {
  return !(first < second);
}

// "x < y" is "(x <=> y) < 0", and "y >= x" is "0 >= (x <=> y)".
struct Order {
  int *operator<(int) const;
  friend long operator>=(int, const Order &);
};
struct Ordered {
  Order operator<=>(int) const;
};
int *rewritten(const Ordered &value) { return value < 1; }
long swapped(const Ordered &value) { return 1 >= value; }

bool same(int first, int second) { return first == second; }
bool different(int *first, int *second) { return first != second; }
bool is_null(int *pointer) { return !pointer; }
