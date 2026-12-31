// Static member function templates and names with written template arguments in
// parallel regions. The outlined functions are outside of the classes and
// namespaces, so they have to name them.
#include <cstdio>

namespace outer {
struct Plain {
  template <typename Number> static Number next(Number number) {
    return number + 1;
  }
  template <int count, typename Number> static Number add(Number number) {
    return number + count;
  }
  int unqualified(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += next(number) + add<2>(number);
    return sum;
  }
  struct Inner {
    template <typename Number> static Number twice(Number number) {
      return 2 * number;
    }
  };
};

template <int count> int more(int number) { return number + count; }
template <int count> int constant = 10 * count;
template <typename Number> Number same(Number number) { return number; }
typedef int Integer;
namespace {
template <int count> int hidden(int number) { return number + 100 * count; }
} // namespace

int inNamespace(int number) {
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += Plain::next(number) + Plain::Inner::twice(number);
  return sum;
}
int withArguments(int number) {
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += more<1>(number) + outer::more<2>(number) + constant<1> +
         hidden<1>(number) + Plain::add<3>(number);
  return sum;
}
// Only the arguments make these friends known: no qualified name finds them.
struct Owner {
  int number;
  friend int peek(Owner owner) { return owner.number; }
  template <int count> friend int peek(Owner owner) {
    return owner.number + count;
  }
};
// Before C++20, peek<5> needs a visible template with this name.
template <typename Number> Number peek();
int withFriends(int number) {
  Owner owner = {number};
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += peek(owner) + peek<5>(owner);
  return sum;
}
// Without braces, the lambda moves into a new block.
int inLambda(int number) {
  int result = 0;
#pragma omp parallel for num_threads(2) lastprivate(result)
  for (int index = 0; index < 4; ++index)
    result = [](Integer value) {
      return same(value) + more<4>(value) + same<Integer>(value) +
             Plain::next<Integer>(value);
    }(number + index);
  return result;
}
} // namespace outer

// Other functions with these names
template <int count> int more(int number) { return number - count; }
template <typename Number> Number same(Number number) { return -number; }

template <typename Type> struct Box {
  template <typename Number> static Type convert(Number number) {
    return static_cast<Type>(number);
  }
  static Type half(Type number) {
    Type result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
    result = convert(number / 2.0);
    return result;
  }
};

struct Derived : outer::Plain {
  int inherited(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += next(number) + Plain::next(number) + Derived::next(number);
    return sum;
  }
};

int apply(int (*function)(int), int number) { return function(number); }

int main() {
  int number = 3;
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += outer::Plain::next(number) + ::outer::Plain::add<4>(number);
  std::printf("calls %d\n", sum);
  std::printf("class %d\n", outer::Plain().unqualified(number));
  std::printf("namespace %d\n", outer::inNamespace(number));
  std::printf("arguments %d\n", outer::withArguments(number));
  std::printf("friends %d\n", outer::withFriends(number));
  std::printf("lambda %d\n", outer::inLambda(number));
  std::printf("template %d %.1f\n", Box<int>::half(9), Box<double>::half(9));
  std::printf("derived %d\n", Derived().inherited(number));

  sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
    using outer::Plain;
    sum += Box<int>::convert(number + 0.5) + Plain::next(number);
    sum += more<1>(number) + Box<int>::convert<double>(2.5);
    sum += apply(&Plain::next<int>, number) + apply(Plain::next, number);
  }
  std::printf("block %d\n", sum);

  sum = 0;
#pragma omp parallel for num_threads(outer::Plain::next(1))                    \
    schedule(static, Box<int>::convert(2.5)) reduction(+ : sum)
  for (int i = 0; i < 10; ++i)
    sum += outer::Plain::Inner::twice(i);
  std::printf("clauses %d\n", sum);
  return 0;
}
