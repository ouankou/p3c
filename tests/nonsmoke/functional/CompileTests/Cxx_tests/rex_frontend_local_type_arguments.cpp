// Templates whose arguments are types that functions declare: lambdas, classes
// and enumerations.  Some of these functions are never used.

template <typename F> int each(int value, F function) {
  return function(value);
}
template <typename F> struct Hold {
  F function;
  int run(int value) { return function(value); }
  template <typename G> int both(G other, int value) {
    return function(value) + other(value);
  }
};
template <typename F> Hold<F> makeHold(F function) { return Hold<F>{function}; }
template <typename T> int sizeOfTarget(T *) {
  return static_cast<int>(sizeof(T));
}

struct Converter {
  int number;
  explicit Converter(int value);
  int later(int value);
};
inline Converter::Converter(int value) {
  each(value, [this](int copy) {
    number = copy;
    return 1;
  });
}
inline int Converter::later(int value) {
  return Hold<int (*)(int)>{[](int a) { return a; }}.run(value) +
         makeHold([this](int a) { return number + a; }).run(value);
}

inline int nested(int value) {
  return each(value, [](int outer) {
    return each(outer, [outer](int inner) { return outer + inner; });
  });
}
inline int localTypes(int value) {
  struct Local {
    int first, second;
  };
  enum Kind { one = 1 };
  Local local = {value, value};
  Kind kind = one;
  return sizeOfTarget(&local) / sizeOfTarget(&local.first) + kind;
}
inline int localClasses(int value) {
  struct Increment {
    int operator()(int a) const { return a + 1; }
  };
  Hold<Increment> hold{};
  return hold.run(value) + hold.both([](int a) { return a; }, value) +
         makeHold(Increment{}).run(value);
}
template <typename T> int instance(T value) {
  return each(value, [value](int a) { return a + static_cast<int>(value); }) +
         makeHold([](T a) { return a; }).run(value);
}

inline int neverUsed(int value) {
  auto twice = makeHold([](int a) { return 2 * a; });
  struct Decrement {
    int operator()(int a) const { return a - 1; }
  };
  return twice.run(value) + Hold<Decrement>{}.run(value) +
         instance<short>(value) + each(value, [](int a) { return -a; });
}

int main() {
  int failures = 0;
  Converter converter(2);
  failures += converter.number != 2 || converter.later(3) != 8;
  failures += nested(2) != 4;
  failures += localTypes(1) != 3;
  failures += localClasses(1) != 7;
  failures += instance<int>(1) != 3 || instance<long>(2) != 6;
  return failures;
}
