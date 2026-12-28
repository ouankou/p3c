// Regions in the bodies of lambdas
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>

static int global = 1;

static const auto at_scope = [](int n) {
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += n + global;
  return sum;
};

struct host {
  int x;
  std::vector<int> items;

  int members() {
    auto add = [this](int n) {
#pragma omp parallel for num_threads(3)
      for (int i = 0; i < (int)items.size(); ++i)
        items[i] += n * x;
    };
    add(1);
    add(2);
    int sum = 0;
    for (int item : items)
      sum += item;
    return sum;
  }

  int captures() {
    int k = 3, m = 4;
    auto f = [k, &m, this, extra = k * 2](int n) mutable {
      int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
      {
#pragma omp atomic
        k += 1;
#pragma omp atomic
        m += 1;
#pragma omp barrier
        sum += k + m + x + extra + n;
      }
      return sum + k;
    };
    int first = f(1);
    int second = f(2);
    return first * 1000 + second + k + m;
  }
};

static int nested() {
  int total = 0;
  auto outer = [&total](int n) {
    auto inner = [&](int m) {
#pragma omp parallel num_threads(2) shared(total)
#pragma omp critical
      total += n + m;
    };
    inner(1);
#pragma omp parallel num_threads(2)
    {
      auto in_region = [&](int m) {
#pragma omp critical(name)
        total += m;
      };
      in_region(2);
    }
  };
  outer(5);
  return total;
}

// The lambda has a copy of the thread's copy.
static int private_copies() {
  int a = 1, sum = 0;
#pragma omp parallel num_threads(2) firstprivate(a) reduction(+ : sum)
  {
    a += 1;
    auto f = [a, &sum](int n) {
#pragma omp parallel num_threads(1) reduction(+ : sum)
      sum += a + n;
    };
    f(1);
#pragma omp task shared(sum) firstprivate(a)
    {
      auto g = [&] {
#pragma omp atomic
        sum += a;
      };
      g();
    }
#pragma omp taskwait
  }
  return sum;
}

static int tasks(int n) {
  std::function<int(int)> fibonacci = [&](int k) -> int {
    if (k < 2)
      return k;
    int a, b;
#pragma omp task shared(a)
    a = fibonacci(k - 1);
#pragma omp task shared(b)
    b = fibonacci(k - 2);
#pragma omp taskwait
    return a + b;
  };
  int result = 0;
#pragma omp parallel num_threads(4)
#pragma omp single
  result = fibonacci(n);
  return result;
}

static auto counter(int start) {
  return [start]() mutable {
#pragma omp parallel num_threads(2)
#pragma omp critical
    ++start;
    return start;
  };
}

static int argument() {
  std::vector<int> values = {5, 3, 9, 1};
  int calls = 0;
  std::for_each(values.begin(), values.end(), [&](int &value) {
#pragma omp parallel for num_threads(3) reduction(+ : value)
    for (int i = 0; i < 10; ++i) {
      value += i;
#pragma omp atomic
      ++calls;
    }
  });
  return values[0] + values[3] * 100 + calls * 10000;
}

template <typename T> static T in_template(T start) {
  auto f = [start](T n) {
    T sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += start + n;
    return sum;
  };
  return f(3);
}

template <typename T> struct box {
  T value;
  static int shared;

  T run(T x) {
    auto f = [this, x](int n) {
      T sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
      {
        T y = x;
        sum += y + value + n + shared;
      }
      return sum;
    };
    return f(1);
  }
};
template <typename T> int box<T>::shared = 3;

int main() {
  host h = {5, {1, 2, 3, 4}};
  std::printf("%d %d\n", at_scope(3), h.members());
  std::printf("%d %d %d\n", h.captures(), nested(), private_copies());
  auto next = counter(3);
  next();
  std::printf("%d %d %d\n", tasks(12), next(), argument());
  std::printf("%g %d\n", in_template(1.5), in_template(2));
  std::printf("%d %g\n", box<int>{4}.run(1), box<double>{0.5}.run(1.5));
  return 0;
}
