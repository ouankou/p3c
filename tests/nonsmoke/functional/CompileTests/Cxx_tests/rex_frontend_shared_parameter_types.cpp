// Several parameters of one function that have the type of the same expression
template <class T> int both(decltype(T()), decltype(T()));
template <class T> int both(decltype(T()) first, decltype(T()) second) {
  return first - second;
}

// The type of a parameter or of the result can use the type, too.
template <class T> int apply(decltype(T()), int (*)(decltype(T())));
template <class T>
int apply(decltype(T()) value, int (*function)(decltype(T()))) {
  return function(value);
}
template <class T>
int applyToBoth(int (*function)(decltype(T()), decltype(T())),
                decltype(T()) value) {
  return function(value, value);
}
template <class T>
decltype(T()) add(decltype(T()) first, decltype(T()) second) {
  return first + second;
}
template <class T, class U>
auto sum(T one, U other, decltype(one + other), decltype(one + other))
    -> decltype(one + other);
template <class T, class U>
auto sum(T first, U second, decltype(first + second) third,
         decltype(first + second) fourth) -> decltype(first + second) {
  return first + second + third + fourth;
}

template <class T> struct Pair {
  T first;
  T second;
  Pair(decltype(T()), decltype(T()));
  int distance(decltype(T()), decltype(T())) const;
  static int order(const decltype(T()) &, const decltype(T()) &);
  static int spelled(__typeof__(T() + 1), long, __typeof__(T() + 1));
};
template <class T>
Pair<T>::Pair(decltype(T()) one, decltype(T()) other)
    : first(one), second(other) {}
template <class T>
int Pair<T>::distance(decltype(T()) one, decltype(T()) other) const {
  return (first - one) + (second - other);
}
template <class T>
int Pair<T>::order(const decltype(T()) &one, const decltype(T()) &other) {
  return one < other ? 1 : 2;
}
template <class T>
int Pair<T>::spelled(__typeof__(T() + 1) one, long factor,
                     __typeof__(T() + 1) other) {
  return (one + other) * factor;
}

int negate(int value) { return -value; }
int multiply(int first, int second) { return first * second; }

int main() {
  int failures = both<int>(5, 3) != 2;
  failures += apply<int>(4, negate) != -4;
  failures += applyToBoth<int>(multiply, 3) != 9;
  failures += add<int>(2, 3) != 5;
  failures += sum(1, 2, 3, 4) != 10;
  failures += Pair<int>(6, 8).distance(1, 2) != 11;
  failures += Pair<int>::order(1, 2) != 1;
  failures += Pair<int>::spelled(1, 2, 3) != 8;
  return failures;
}
