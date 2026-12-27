// An extern declaration in a block names a variable of the namespace around
// it, also ahead of the variable's first declaration outside of a function.

int first() {
  extern int counter;
  {
    extern int counter;
    ++counter;
  }
  return counter;
}

int second() {
  int counter = 10;
  {
    extern int counter, *selected;
    counter += *selected;
  }
  return counter;
}

int counter;
int *selected = &counter;

namespace outer {
int counter = 100;
namespace inner {
int get() {
  extern int counter;
  extern const int limit;
  return counter + limit;
}
int counter = 5;
extern const int limit = 6;
} // namespace inner
} // namespace outer

// The first declaration of a variable can be in a function that nothing uses.
inline long unused() {
  extern long number;
  return number;
}

struct object {
  int get() const {
    extern long number;
    auto from_lambda = [] {
      extern long number;
      return number;
    };
    return number + from_lambda();
  }
};

template <class T> T from_template(T x) {
  extern long number;
  extern T of_dependent_type;
  return x + number + of_dependent_type;
}

long number = 7;
long of_dependent_type = 8;

// The place of a definition is not always in the namespace of its function.
namespace late {
template <class T> struct holder {
  T get(T x);
  int specialized();
};
} // namespace late

template <class T> T late::holder<T>::get(T x) {
  extern long number;
  return x + number;
}

template <> int late::holder<int>::specialized() {
  extern long number;
  return number;
}

namespace late {
long number = 20;
}

extern "C" {
int linkage() {
  extern int c_variable;
  return c_variable;
}
int c_variable = 9;
}

int main() {
  extern long number;
  if (first() != 1)
    return 1;
  if (second() != 10 || counter != 2)
    return 2;
  if (outer::inner::get() != 11 || outer::counter != 100)
    return 3;
  if (object().get() != 14 || from_template(1L) != 16)
    return 4;
  if (late::holder<long>().get(1) != 21 ||
      late::holder<int>().specialized() != 20)
    return 5;
  if (number != 7)
    return 6;
  return linkage() - 9;
}
