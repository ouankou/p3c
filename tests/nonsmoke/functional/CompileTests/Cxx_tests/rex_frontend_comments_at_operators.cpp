// Comments and conditionals next to the operators that classes define keep
// their places.  The functions of these operators aren't written.

struct Number {
  int value;
  Number(int number) : value(number) {}
  Number operator-() const { return -value; }
  Number operator-(const Number &other) const { return value - other.value; }
  void operator--() { --value; }
  Number operator--(int) {
    Number before = value;
    --value;
    return before;
  }
  void operator-=(int other) { value -= other; }
  int operator[](int index) const { return value + index; }
  int operator()(int first, int second) const { return first * second; }
  int operator()() const { return value; }
  const Number *operator->() const { return this; }
  const Number *self() const { return this; }
};

int operator*(const Number &number) { return number.value; }
bool operator!(const Number &number) { return number.value == 0; }
Number operator+(const Number &first, const Number &second) {
  return first.value + second.value;
}
bool operator==(const Number &first, const Number &second) {
  return first.value == second.value;
}
Number &operator++(Number &number) {
  ++number.value;
  return number;
}
Number operator++(Number &number, int) { return number.value++; }
Number &operator+=(Number &number, int other) {
  number.value += other;
  return number;
}
int operator,(const Number &first, const Number &second) {
  return first.value * second.value;
}
template <class T> int operator%(const Number &number, T other) {
  return number.value % other;
}

int functions(Number a, Number b) {
  int total = /* 1 */ * /* 2 */ a /* 3 */;
  total += /* 4 */ !/* 5 */ a /* 6 */;
  Number c = /* 7 */ a /* 8 */ + /* 9 */ b /* 10 */;
  total += /* 11 */ c /* 12 */ == /* 13 */ b /* 14 */;
  /* 15 */ ++/* 16 */ c /* 17 */;
  c /* 18 */++ /* 19 */;
  c /* 20 */ += /* 21 */ 2 /* 22 */;
  total += (/* 23 */ a /* 24 */, /* 25 */ b /* 26 */);
  total += /* 27 */ c /* 28 */ % /* 29 */ 4 /* 30 */;
  return total + /* 31 */ * /* 32 */ c;
}

int members(Number a, Number b) {
  int total = *a /* 33 */;
  total -= *(-/* 34 */ a /* 35 */) * -2;
  Number c = /* 36 */ a /* 37 */ - /* 38 */ b /* 39 */;
  /* 40 */ --/* 41 */ c /* 42 */;
  c /* 43 */-- /* 44 */;
  c /* 45 */ -= /* 46 */ 2 /* 47 */;
  total += /* 48 */ c /* 49 */[/* 50 */ 3 /* 51 */] /* 52 */;
  total += /* 53 */ c /* 54 */ (/* 55 */ 3 /* 56 */, /* 57 */ 4 /* 58 */);
  total += /* 59 */ c /* 60 */ () /* 61 */;
  return total + /* 62 */ c /* 63 */->/* 64 */ value /* 65 */;
}

int conditionals(Number a, Number b) {
  int total = *
#ifdef SHORT
              a;
#else
              b;
#endif
  total += !
#ifdef SHORT
           a
#else
           b
#endif
      ;
  Number c = a +
#ifdef SHORT
             a;
#else
             b;
#endif
  Number d = -
#ifdef SHORT
             a;
#else
             b;
#endif
  total += c
#ifdef SHORT
               ->value;
#else
               .value;
#endif
  total += c->
#ifdef SHORT
           value;
#else
           self()
               ->value;
#endif
  return total + *c + *d;
}

int main() {
  if (functions(3, 4) != 29 || members(3, 4) != -3)
    return 1;
#ifdef SHORT
  return conditionals(3, 4) == 18 ? 0 : 2;
#else
  return conditionals(3, 4) == 21 ? 0 : 2;
#endif
}
