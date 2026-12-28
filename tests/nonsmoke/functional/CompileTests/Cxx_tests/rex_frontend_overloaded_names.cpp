// Overloaded functions named in templates: their addresses, which each instance
// selects, and types that depend on a call of them.

int twice(int value) { return 2 * value; }
long twice(long value) { return 2 * value; }
template <typename T> int thrice(T value) {
  return static_cast<int>(3 * value);
}

int apply(int (*function)(int), int value) { return function(value); }
template <typename T> int applyTo(int (*function)(T), T value) {
  return function(value);
}

template <typename T> int addressesAsArguments(T value) {
  return apply(&twice, 1) + applyTo(&twice, value) +
         applyTo(&thrice<T>, value) + applyTo<T>(&thrice, value);
}

template <typename T> int addressesInVariables(T value) {
  int (*first)(T) = &twice;
  int (*second)(T) = twice;
  int (*third)(int) = &twice;
  first = &twice;
  return first(value) + second(value) + third(1);
}

struct Pair {
  int (*first)(int);
  int (*second)(int);
};

template <typename T> int sizeTimes(int value) {
  return value * static_cast<int>(sizeof(T));
}

template <typename T> struct Holder {
  Pair entries;
  constexpr Holder() : entries{&sizeTimes<T>, sizeTimes<T>} {}
  static int same(T value) { return static_cast<int>(value); }
  static int same(T *value) { return static_cast<int>(*value); }
  int select(T value) {
    int (*by_value)(T) = &same;
    int (*by_address)(T *) = &Holder::same;
    return by_value(value) + by_address(&value);
  }
};

template <typename T> struct Plain {
  using type = T;
};
template <typename T> struct Plain<T &> {
  using type = T;
};
template <typename T> using PlainType = typename Plain<T>::type;

template <typename T> T pass(T value) { return value; }
template <typename Iterator> Iterator &reserve(Iterator &position, int) {
  return position;
}
template <typename T> T &&make();

template <typename T> using Passed = PlainType<decltype(pass(T()))>;
template <typename T>
using Reserved = PlainType<decltype(reserve(make<T &>(), 0))>;

// Parameters whose type names the called function in another declaration.
template <typename T> int inLambda(T value) {
  using type = Passed<T>;
  auto same = [](type argument) { return argument; };
  return same(value);
}
template <typename T> int inLocalClass(T value) {
  using type = PlainType<decltype(pass(value))>;
  struct Local {
    int same(type argument) { return argument; }
  };
  return Local().same(value);
}
template <typename Out> Out write(Out out, char character) {
  using iterator = Reserved<Out>;
  auto put = [=](iterator position) {
    *position++ = character;
    return position;
  };
  return put(reserve(out, 1));
}

int main() {
  int failures = 0;
  failures += addressesAsArguments(1) != 10;
  failures += addressesInVariables(1) != 6;
  Holder<short> holder;
  failures += holder.entries.first(3) != 3 * static_cast<int>(sizeof(short));
  failures += holder.entries.second(1) != static_cast<int>(sizeof(short));
  failures += holder.select(4) != 8;
  failures += inLambda(5) != 5 || inLocalClass(6) != 6;
  char text[2] = {0, 0};
  failures += write(text + 0, 'x') != text + 1 || text[0] != 'x';
  return failures;
}
