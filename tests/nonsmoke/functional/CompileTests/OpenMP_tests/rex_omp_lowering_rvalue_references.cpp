// Parameters and variables that are rvalue or forwarding references keep what
// they refer to, their value category and the type that decltype gives.
#include <cstdio>
#include <utility>

struct Token {
  int value;
  explicit Token(int k) : value(k) {}
  Token(Token &&other) : value(other.value) { other.value = -1; }
};

struct Counted {
  int value;
  Counted(int k) : value(k) {}
  Counted(const Counted &other) : value(other.value + 10) {}
};

static int category(int &&) { return 1; }
static int category(int &) { return 2; }
static int twice(int index) { return 2 * index; }
static int take(Token token) { return token.value; }

// A function object of any kind.
template <class F> int each(int n, F &&f) {
  int sum = 0;
#pragma omp parallel for num_threads(2) reduction(+ : sum)
  for (int i = 0; i < n; ++i)
    sum += f(i);
  return sum;
}

template <class T> struct Table {
  T values[4];
  template <class F> Table &apply(F &&f) {
#pragma omp parallel for num_threads(2)
    for (int i = 0; i < 4; ++i)
      values[i] = std::forward<F>(f)(values[i], i);
    return *this;
  }
};

// The region changes the object, for a temporary as well as for a variable.
template <class T> int change(T &&x) {
  int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    result = category(static_cast<decltype(x)>(x)) * 10 +
             category(std::forward<T>(x));
    x += 1;
  }
  return result * 10 + x;
}

// Copies of the object.
template <class T> int copy(T &&x) {
  int result = 0;
#pragma omp parallel num_threads(1) firstprivate(x) shared(result)
  {
    result = x.value;
    x.value = 7;
  }
  return result * 100 + x.value;
}

template <class T> int tasks(T &&x) {
  int first = 0;
  int second = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
#pragma omp task firstprivate(x) shared(first)
    {
      first = x;
      x = 50;
    }
#pragma omp taskwait
#pragma omp task shared(x, second)
    {
      second = x;
      x += 5;
    }
  }
  return first * 100 + second * 10 + x;
}

template <class T> int clauses(T &&x, T &&y, T &&z) {
#pragma omp parallel for num_threads(2) private(x) lastprivate(y)              \
    reduction(+ : z)
  for (int i = 0; i < 4; ++i) {
    x = i;
    y = x * 2;
    z += y;
  }
  return x * 10000 + y * 100 + z;
}

static int plain(int &&x, Token &&token, int (&&view)[2]) {
  int result = 0;
#pragma omp parallel num_threads(2) shared(x, token, view, result)
#pragma omp single
  {
    result = take(std::move(token)) * 100 + x * 10 + view[1];
    x = 4;
    view[0] = 5;
  }
#pragma omp parallel num_threads(1) firstprivate(x, view)
  {
    result += x + view[0];
    x = 60;
    view[1] = 70;
  }
  return result * 100 + x * 10 + view[0] + view[1] + token.value;
}

static int variables() {
  int original = 2;
  int result = 0;
  int &&temporary = original + 1;
  auto &&name = original;
  const int &&fixed = 4;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
    temporary += 1;
    name += 1;
    result = temporary * 100 + name * 10 + fixed;
  }
  return result * 10 + original;
}

int main() {
  int squares[4];
  const int sum = each(4, [&](int i) { return squares[i] = i * i; });
  auto other = [&](int i) { return squares[i]; };
  std::printf("%d %d %d %d %d\n", sum, squares[3], each(4, other),
              each(4, twice), each(4, &twice));

  Table<double> table = {{1, 2, 3, 4}};
  int factor = 3;
  auto scale = [factor](double v, int i) { return v * factor + i; };
  table.apply(scale).apply([](double v, int) { return v / 2; });
  std::printf("%g %g\n", table.values[0], table.values[3]);

  int number = 2;
  std::printf("%d ", change(1));
  std::printf("%d ", change(number));
  std::printf("%d\n", number);

  Counted counted(1);
  std::printf("%d ", copy(Counted(2)));
  std::printf("%d %d\n", copy(counted), counted.value);

  std::printf("%d ", tasks(3));
  std::printf("%d ", tasks(number));
  std::printf("%d\n", number);

  int a = 1, b = 2, c = 3;
  std::printf("%d ", clauses(1, 2, 3));
  std::printf("%d ", clauses(a, b, c));
  std::printf("%d %d %d\n", a, b, c);

  std::printf("%d %d\n", plain(1, Token(2), {1, 3}), variables());
  return 0;
}
