// Calls in the initializers of variable templates.  Only those of the instances
// are executed.
struct number {
  int get() { return 1; }
};
template <typename T> int variable = T().get();
template <typename T> int partial = 0;
template <typename T> int partial<T *> = T().get() + 1;

template <typename T> struct holder {
  static int member;
  template <typename U> static int nested;
};
template <typename T> int holder<T>::member = T().get() + 2;
template <typename T>
template <typename U>
int holder<T>::nested = T().get() + U().get() + 2;

int main() {
  int values = variable<number> + partial<number *> + holder<number>::member +
               holder<number>::nested<number>;
  return values - (1 + 2 + 3 + 4);
}
