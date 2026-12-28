#include <cstdio>

// Types and functions that lambdas and local classes declare, used in regions
template <typename T> T triple(T value);

int in_lambda(int n) {
  auto work = [](int start) {
    struct counter {
      int value;
      int next() { return ++value; }
    } first = {start};
    enum { step = 10 };
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum) firstprivate(first)
    {
      counter copy = first;
      sum += copy.next() + step;
    }
    return sum;
  };
  return work(n);
}

int in_nested_lambda(int n) {
  struct pair {
    int a, b;
  } outer = {n, 2};
  auto work = [&](int start) {
    struct pair {
      int c;
    };
    auto inner = [&](int factor) {
      pair own = {factor};
      int sum = 0;
#pragma omp parallel for num_threads(2) reduction(+ : sum)
      for (int i = 0; i < 4; ++i)
        sum += i * own.c + outer.a * outer.b;
      return sum;
    };
    return inner(start);
  };
  return work(3);
}

int in_local_class(int n) {
  struct worker {
    int value;
    int sum(int count) {
      int total = 0;
#pragma omp parallel for num_threads(2) reduction(+ : total)
      for (int i = 0; i < count; ++i)
        total += value + i;
      return total;
    }
  } object = {n};
  return object.sum(4);
}

// The lambdas have the object, but no copies of its members.
int in_lambda_of_member() {
  struct worker {
    const int value = 3;
    int other = 4;
    int by_this() {
      auto work = [this](int n) {
        int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
        sum += value + other + n;
        return sum;
      };
      return work(1);
    }
    int by_pointer() const {
      const worker *self = this;
      auto work = [self, by = other] {
        int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
        sum += self->value + by;
        return sum;
      };
      return work();
    }
  } object;
  return object.by_this() * 100 + object.by_pointer();
}

int with_prototype(int n) {
  auto work = [](int start) {
    int triple(int);
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += triple(start);
    return sum;
  };
  return work(n);
}

static int apply(int (*function)(int), int x) { return function(x); }

// Only the names of member functions tell the class.
int by_member_functions(int n) {
  struct tools {
    int value;
    static int seven() { return 7; }
    static int twice(int x) { return 2 * x; }
    int add(int x) { return value + x; }
    struct more {
      static int three() { return 3; }
    };
  };
  int sum = 0;
#pragma omp parallel num_threads(3) reduction(+ : sum)
  sum += tools::seven() + n;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += apply(tools::twice, n) + tools::more::three();
#pragma omp parallel num_threads(2) reduction(+ : sum)
  {
    auto member = &tools::add;
    struct local {
      static int hundred() { return 100; }
    };
    sum += (member != nullptr) + local::hundred();
  }
  return sum;
}

int triple(int value) { return 3 * value; }

int main() {
  std::printf("%d\n", in_lambda(1));
  std::printf("%d\n", in_nested_lambda(5));
  std::printf("%d\n", in_local_class(2));
  std::printf("%d\n", in_lambda_of_member());
  std::printf("%d\n", with_prototype(4));
  std::printf("%d\n", by_member_functions(1));
  return 0;
}
