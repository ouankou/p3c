// Lambdas inside of regions. An outlined region gets `this` and the variables
// around it in another form, and the captures of a lambda have to follow.
#include <cstdio>
#include <string>
#include <vector>

struct Node {
  int x;
  Node *next;
};

static int captures() {
  int result = 0, step = 4;
  Node node = {5, nullptr}, *pointer = &node;
#pragma omp parallel num_threads(2) shared(result, step, pointer)
#pragma omp single
  {
    int own = 3;
    auto none = [] { return 1; };
    auto mixed = [&, step] {
      result += step;
      return own;
    };
    auto copied = [pointer](int k) { return pointer->x + k; };
    auto generic = [own, &result](auto k) { return own + k + result; };
    auto named = [k = step + 1]() mutable { return ++k; };
    result += none();
    result += mixed();
    result += copied(2) * 10;
    result += generic(1) + (int)generic(2L);
    result += named() * 1000;
  }
#pragma omp parallel for num_threads(2) reduction(+ : result)
  for (int i = 0; i < 10; i++) {
    auto scaled = [i](int k) { return k * i; };
    auto add = [&result](int k) { result += k; };
    add(scaled(2));
  }
  return result;
}

struct Host {
  int x;
  int get() const { return x * 3; }
  int run() {
    int result = 0, add = 100;
    Node node = {7, nullptr}, *pointer = &node;
    node.next = pointer;
#pragma omp parallel num_threads(2) shared(result, pointer, add)
#pragma omp single
    {
      auto explicit_this = [this, pointer] {
        return this->x + pointer->next->x;
      };
      auto by_reference = [&] {
        x += 1;
        return get() + pointer->x + add;
      };
      auto nested = [=] {
        auto inner = [this] { return x + this->get(); };
        return inner() + add;
      };
      auto named = [this, k = x + 1]() mutable {
        k += x;
        return k;
      };
      result = explicit_this();
      result += by_reference();
      result += nested();
      result += named();
    }
#pragma omp parallel num_threads(2) shared(result)
#pragma omp single
#pragma omp task shared(result)
    {
      x++;
      auto twice = [this] { return x * 2; };
      result += twice() + this->x;
    }
    return result;
  }
};

static int tasks() {
  int result = 1, late = 0;
  std::string text = "abc";
#pragma omp parallel num_threads(2) shared(result, text, late)
#pragma omp single
  {
#pragma omp task shared(result, text, late)
    {
      auto by_copy = [result, text] { return result * 10 + (int)text.size(); };
      auto all = [=] { return result + (int)text.size(); };
      auto by_reference = [&result, &text] {
        result++;
        text += "d";
      };
      result = 7;
      late = by_copy() * 100 + all();
      by_reference();
    }
#pragma omp taskwait
  }
  return late * 100 + result + (int)text.size();
}

template <typename T> struct Outer {
  struct Inner {
    T x;
    T add(T k) {
      x += k;
      return x;
    }
    T run(T extra) {
      T result = 0;
#pragma omp parallel num_threads(2) shared(result, extra)
#pragma omp single
#pragma omp task shared(result, extra)
      {
        auto sum = [this, extra] { return this->x + add(1) + extra; };
        result = sum();
        result += add(2);
      }
      return result;
    }
  };
};
template <typename Function> static int apply(Function function) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(result, function)
#pragma omp single
  {
    auto after = [&function](int k) { return function(k) + 1; };
    result = after(3);
  }
  return result;
}
static int twice(int x) { return 2 * x; }

// What a task gets of variables with other types than the ones above.
struct Base {
  int value;
  virtual int get() const { return value; }
  virtual ~Base() {}
};
struct Derived : Base {
  int get() const override { return value * 2; }
};
static int counter = 5;
static int shared(int &reference, const int &constant, int (&array)[3],
                  int *pointer, Base &base, int (*function)(int)) {
  static int kept = 1;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(reference, constant, array, pointer, base, function,   \
                            kept)
  {
    reference += constant + array[1] + *pointer + base.get() + function(3);
    array[2] = 9;
    kept++;
    counter++;
  }
  return reference + array[2] + kept + counter;
}
template <typename T> static T total(const std::vector<T> &values, T start) {
  T sum = start;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(sum, values)
  {
    for (const T &value : values)
      sum += value;
  }
  return sum;
}

int main() {
  Host host = {4};
  Outer<int>::Inner inner = {6};
  Outer<double>::Inner other = {.5};
  std::printf("%d\n%d\n%d\n", captures(), host.run(), tasks());
  std::printf("%d %g %d\n", inner.run(10), other.run(1), apply(twice));

  int reference = 1, array[3] = {1, 2, 3}, value = 4;
  Derived derived;
  derived.value = 10;
  std::printf("%d\n", shared(reference, value, array, &value, derived, twice));
  std::printf("%d %g\n", total(std::vector<int>{1, 2, 3}, 4),
              total(std::vector<double>{.5, 1}, 1.));
}
