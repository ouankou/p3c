// The body of a closure uses the variables of the function around it.  Both can
// be instantiated late, and the closure can be reached first.

template <class F> constexpr int size_of_closure = sizeof(F);

template <class F, class A> auto visit(F &&function, A argument) {
  return function(argument);
}

template <class C> int handle(C c) {
  const bool parse = c > 1;
  int calls = 0;
  int first = visit(
      [&](auto x) {
        ++calls;
        if (parse)
          return int(x);
        return 2;
      },
      1.5);
  auto second = [&](auto x) {
    auto inner = [&](auto y) {
      if (parse)
        ++calls;
      return y;
    };
    return visit(inner, x) + size_of_closure<decltype(inner)> * 0;
  };
  return first + second(4) + calls;
}

struct counter {
  int count = 0;

  template <class T> int add(T amount) {
    T twice = amount + amount;
    return visit(
        [this, twice](auto offset) {
          count += int(twice);
          return count + offset;
        },
        1);
  }
};

int main() {
  counter numbers;
  return handle('a') - 7 + handle(0) - 7 + numbers.add(2L) - 5 +
         numbers.add(short(1)) - 7;
}
