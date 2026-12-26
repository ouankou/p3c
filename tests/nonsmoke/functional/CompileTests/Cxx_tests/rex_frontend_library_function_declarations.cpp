// Functions that are declared again in a block, or together with others.

extern "C" {
int abs(int), puts(const char *);
double sqrt(double), fabs(double);
}

int twice(int x) { return 2 * x; }
int twice(int), thrice(int);

int in_a_block() {
  int twice(int), thrice(int), value = 1;
  return twice(value) + thrice(2);
}
int thrice(int x) { return 3 * x; }

namespace n {
int increment(int x) { return x + 1; }
int increment(int), decrement(int);
int in_a_block() {
  int increment(int), decrement(int);
  return increment(1) + decrement(2);
}
int decrement(int x) { return x - 1; }
} // namespace n

struct counter {
  int next(), previous();
  friend int twice(int), fourfold(int);
  int value;
};
int counter::next() { return ++value; }
int counter::previous() { return --value; }
int fourfold(int x) { return twice(twice(x)); }

int main() {
  counter c = {fourfold(1)};
  return c.next() + c.previous() + in_a_block() + n::in_a_block() + abs(-1) -
                     static_cast<int>(fabs(sqrt(4.0))) >
                 0
             ? 0
             : 1;
}
