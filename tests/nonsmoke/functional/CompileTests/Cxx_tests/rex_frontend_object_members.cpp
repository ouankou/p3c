// Members can be named through an object. The name is looked up in the object's
// class, and needs a qualifier only if another class hides it. The types of
// lambdas and classes without a name couldn't be written as a qualifier.

#include <cstdio>

template <typename T> struct Box {
  static const int number = 5;
  static int count;
  enum { size = 7 };
  T value;
  int sizeOfValue() const { return sizeof(value); }
  static int twice(int n) { return 2 * n; }
};
template <typename T> const int Box<T>::number;
template <typename T> int Box<T>::count = 3;

int number = 1000;
int size = 2000;

struct Base {
  static int number;
  enum { size = 2 };
  virtual ~Base() {}
  virtual int run() { return 1; }
  static int call() { return 2; }
};
int Base::number = 11;

struct Derived : Base {
  static int number;
  enum { size = 4 };
  int run() override { return 3 + Base::run(); }
  static int call() { return 4; }
};
int Derived::number = 13;

struct Other {
  static int number;
  enum { size = 6 };
};
int Other::number = 17;

struct Both : Base, Other {};
struct Plain : Base {};

Plain plain;

struct {
  int first, second;
} unnamed = {1, 2};
Plain *get() { return &plain; }

int ofLambda() {
  auto add = [](int a, int b) { return a + b; };
  Box<decltype(add)> box = {add};
  Box<decltype(add)> *pointer = &box;
  box.count += 1;
  ++pointer->count;
  return box.value(box.number, pointer->size) + pointer->number * 100 +
         box.size * 1000 + box.count * 10000;
}

int ofHidden() {
  Derived derived;
  Both both;
  derived.Base::number += 1;
  return derived.number + derived.Base::number * 100 +
         derived.Base::size * 10000 + derived.size * 100000 +
         both.Other::number * 1000000 + both.Base::size * 100000000;
}

int ofCalls() {
  get()->number += 1;
  return get()->number + get()->size * 100 + plain.number * 1000 +
         (int)sizeof(plain.number);
}

int ofFunctions() {
  Derived derived;
  Base *base = &derived;
  return derived.run() + derived.Base::run() * 10 + base->run() * 100 +
         base->Base::run() * 1000 + derived.call() * 10000 +
         derived.Base::call() * 100000 + base->call() * 1000000;
}

int ofUnnamed() {
  struct {
    int value;
  } local = {5};
  Box<decltype(unnamed)> box = {unnamed};
  Box<decltype(local)> inner = {local}, *pointer = &inner;
  box.count += 1;
  return box.value.second + box.twice(3) * 10 + box.number * 100 +
         pointer->value.value * 1000 + pointer->twice(4) * 10000 +
         pointer->size * 100000 + box.count * 1000000 +
         (box.sizeOfValue() == 2 * pointer->sizeOfValue()) * 10000000;
}

template <typename T> int inTemplate(T value) {
  Box<T> box = {value};
  Box<int> other = {2};
  auto same = [](T a) { return a; };
  Box<decltype(same)> inner = {same};
  return box.number + box.size * 10 + other.number * 100 + other.size * 1000 +
         inner.number * 10000 + inner.size * 100000;
}

int main() {
  int failed = 0;
  const auto check = [&](const char *name, int result, int expected) {
    if (result == expected)
      return;
    std::printf("%s: %d instead of %d\n", name, result, expected);
    ++failed;
  };
  check("lambda", ofLambda(), 57512);
  check("hidden", ofHidden(), 217421213);
  check("calls", ofCalls(), 13213 + (int)sizeof(int));
  check("functions", ofFunctions(), 2241414);
  check("unnamed", ofUnnamed(), 14785562);
  check("template", inTemplate(1), 757575);
  return failed;
}
