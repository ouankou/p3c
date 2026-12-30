/* Tasks copy arrays of every size and type with the elements' copy
   constructors. */
#include <cstdio>
#include <string>

// It has no default constructor and no assignment.
struct item {
  explicit item(int value) : value(value) {}
  item(const item &other) : value(other.value) {}
  item &operator=(const item &) = delete;
  int value;
};

// It has two copy constructors.
struct copied {
  copied() : value(0) {}
  copied(copied &other) : value(other.value + 1) {}
  copied(const copied &other) : value(other.value + 10) {}
  int value;
};

typedef double row[3];

int large() {
  static int values[20000];
  int copy[20000], sum = 0;
  for (int i = 0; i < 20000; i++)
    copy[i] = i % 7;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
#pragma omp task firstprivate(copy) shared(values)
    for (int i = 0; i < 20000; i++) {
      copy[i]++;
      values[i] = copy[i];
    }
  }
  for (int i = 0; i < 20000; i++)
    sum += values[i] - copy[i];
  return sum;
}

int items() {
  item values[2][2] = {{item(1), item(2)}, {item(3), item(4)}};
  int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(values) shared(result)
  {
    values[1][0].value += 10;
    result = values[1][0].value * 100 + values[1][1].value;
  }
  return result + values[1][0].value;
}

template <typename T, int N> int constructors(T (&values)[N]) {
  copied other[2];
  const copied constant[2];
  int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(values, other, constant) shared(result)
  result =
      values[N - 1].value * 10000 + other[1].value * 100 + constant[1].value;
  return result;
}

double rows() {
  const row values = {0.5, 1.5, 2.5};
  volatile int flags[2] = {3, 4};
  double result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(values, flags) shared(result)
  result = values[0] + values[2] + flags[1];
  return result;
}

template <typename T, int N> T sum(const T &first) {
  T values[N + 1][2], result = T();
  for (int i = 0; i <= N; i++) {
    values[i][0] = first;
    values[i][1] = first + first;
  }
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(values) shared(result)
  {
    for (int i = 0; i <= N; i++) {
      values[i][0] += values[i][1];
      result += values[i][0];
    }
  }
  return result + values[N][0];
}

// Only the instance knows that this is an array.
template <typename T> int any(T &values) {
  int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(values) shared(result)
  {
    values[0] += 5;
    result = values[0] * values[1];
  }
  return result + values[0];
}

template <typename T> T local_types(T first) {
  struct pair {
    T left, right;
    T sum() const { return left + right; }
  };
  enum { size = 2 };
  pair pairs[size] = {{first, first}, {first + 1, first}};
  auto next = first + 1;
  decltype(next) table[2][2] = {{next, next}, {next, 5}};
  T result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(pairs, table) shared(result)
  result = pairs[0].sum() + pairs[1].sum() + table[1][1];
  return result;
}

// Only its members and friends can copy it.
class guarded {
  guarded(guarded &other) : value(other.value + 1) {}
  friend int copies_of_friend(int value);

public:
  guarded(int value) : value(value) {}
  int copies() {
    guarded pair[2][1] = {{{value}}, {{5}}};
    int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(pair) shared(result)
    result = pair[0][0].value * 10 + pair[1][0].value;
    return result;
  }
  int value;
};

int copies_of_friend(int value) {
  guarded pair[2] = {{value}, {5}}, one(7);
  int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(pair, one) shared(result)
  result = pair[0].value * 100 + pair[1].value * 10 + one.value;
  return result;
}

template <typename T> class guarded_value {
  guarded_value(const guarded_value &other) : value(other.value + 1) {}
  T value;

public:
  guarded_value(T value) : value(value) {}
  static T copies(T first) {
    guarded_value pair[2] = {{first}, {5}};
    T result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(pair) shared(result)
    result = pair[0].value * 10 + pair[1].value;
    return result;
  }
};

// The array lives longer than the function that starts the task.
void later(int *result, int first) {
  int values[] = {first, first + 1, first + 2};
#pragma omp task firstprivate(values, result)
  *result = values[0] * values[1] * values[2];
}

int main() {
  std::printf("%d\n", large());
  std::printf("%d\n", items());
  copied changing[2];
  const copied constant[3];
  std::printf("%d %d\n", constructors(changing), constructors(constant));
  std::printf("%g\n", rows());
  std::printf("%d %g\n", sum<int, 3>(2), sum<double, 1>(0.25));
  std::printf("%s\n", sum<std::string, 1>("ab").c_str());
  int numbers[2] = {1, 2};
  std::printf("%d\n", any(numbers));
  std::printf("%d %g\n", local_types(3), local_types(0.5));
  std::printf("%d %d\n", guarded(3).copies(), copies_of_friend(3));
  std::printf("%d %g\n", guarded_value<int>::copies(3),
              guarded_value<double>::copies(0.5));
  int results[2] = {0, 0};
#pragma omp parallel num_threads(2)
#pragma omp single
  for (int i = 0; i < 2; i++)
    later(&results[i], i + 2);
  std::printf("%d %d\n", results[0], results[1]);
  return 0;
}
