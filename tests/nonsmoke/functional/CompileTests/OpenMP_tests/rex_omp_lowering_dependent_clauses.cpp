// The clauses of a template can depend on its parameters: operands, names and
// calls get their meaning only in the instances.
#include <cstdio>

static int over(int) { return 2; }
static long over(long) { return 3; }
template <typename T> static T twice(T value) { return value + value; }

namespace shapes {
struct square {
  int side;
  square(int side) : side(side) {}
  int threads() const { return side; }
  int threads(int more) const { return side + more; }
  bool operator>(int other) const { return side > other; }
  int operator[](int index) const { return side * index; }
};
static int area(const square &shape) { return shape.side * shape.side; }
} // namespace shapes
static int area(int value) { return value; }

struct small {
  typedef short type;
  static const int limit = 2;
  static int get(int value) { return value + 1; }
  static long get(double) { return 1; }
};
struct large {
  typedef long long type;
  static const int limit = 3;
  static int get(long value) { return static_cast<int>(value) + 2; }
};

template <typename T> struct box {
  T value;
  T *next;
  static int count;
  static int shared() { return 2; }
  int size() const { return static_cast<int>(value) + 1; }
};
template <typename T> int box<T>::count = 3;

template <typename T, class Traits, int N>
static int operands(T n, T *p, const T &c) {
  int sum = 0;
#pragma omp parallel num_threads(n) if (n > 1) reduction(+ : sum)
  sum += 1;
#pragma omp parallel num_threads(n + 1) if (p[1] > N && *p != 0)               \
    reduction(+ : sum)
  sum += 10;
#pragma omp parallel num_threads(n > c ? 1 : N) reduction(+ : sum)
  sum += 100;
#pragma omp parallel num_threads(over(n)) reduction(+ : sum)
  sum += 1000;
#pragma omp parallel num_threads(twice<T>(1)) if (over(1) == 2)                \
    reduction(+ : sum)
  sum += 10000;
#pragma omp parallel num_threads(                                              \
        Traits::limit) if (sizeof(typename Traits::type) > sizeof(T))          \
    reduction(+ : sum)
  sum += 100000;
#pragma omp parallel num_threads(                                              \
        Traits::get(1)) if (typename Traits::type(n) == n) reduction(+ : sum)
  sum += 1000000;
  return sum;
}

template <typename T> static int objects(box<T> b, box<T> *q, T n) {
  int sum = 0;
#pragma omp parallel num_threads(b.value) reduction(+ : sum)
  sum += 1;
#pragma omp parallel num_threads(b.size()) if (q -> size() > b.value)          \
    reduction(+ : sum)
  sum += 10;
#pragma omp parallel num_threads(*q->next) reduction(+ : sum)
  sum += 100;
#pragma omp parallel num_threads(box<T>::count) if (box<T>::shared() == n)     \
    reduction(+ : sum)
  sum += 1000;
#pragma omp parallel for schedule(static, b.value) reduction(+ : sum)
  for (int i = 0; i < q[1].size(); ++i)
    sum += 10000;
  return sum;
}

template <typename Shape> static int shape(Shape s) {
  int sum = 0;
#pragma omp parallel num_threads(area(s)) if (s > 1) reduction(+ : sum)
  sum += 1;
  return sum;
}

template <typename Shape> static int members(const Shape &s) {
  int sum = 0;
#pragma omp parallel num_threads(s.threads()) reduction(+ : sum)
  sum += 1;
#pragma omp parallel num_threads(s.threads(1)) if (s[2] == 4) reduction(+ : sum)
  sum += 10;
  return sum;
}

template <typename T> struct base {
  T inherited;
};

template <typename T> struct loops : base<T> {
  T limit;
  int chunk(int n) const { return n; }
  int chunk(long) const { return 1; }
  static int threads(int n) { return n; }
  static int threads(const char *) { return 1; }
  loops(T limit) : limit(limit) { this->inherited = limit + 1; }

  int run(T n) {
    int sum = 0;
#pragma omp parallel num_threads(limit) if (this -> inherited > n)             \
    reduction(+ : sum)
    sum += 1;
#pragma omp parallel for num_threads(threads(n)) schedule(static, chunk(n))    \
    reduction(+ : sum)
    for (int i = 0; i < this->limit; ++i)
      sum += 10;
#pragma omp parallel num_threads(this->chunk(n)) if (threads("x") == 1)        \
    reduction(+ : sum)
    sum += 100;
#pragma omp parallel num_threads(loops<T>::threads(3)) reduction(+ : sum)
    sum += 1000;
    return sum;
  }
};

template <typename T, int count> struct array {
  T items[count];
  unsigned size() const { return count; }
  bool empty() const { return count == 0; }
  const T &at(int index) const { return items[index]; }
  const T &operator[](int index) const { return items[index]; }
};

template <typename Container> static int sizes(const Container &items) {
  int sum = 0;
#pragma omp parallel num_threads(items.size()) if (!items.empty())             \
    reduction(+ : sum)
  sum += items[0];
#pragma omp parallel num_threads(items.at(1)) reduction(+ : sum)
  sum += 10;
  return sum;
}

int main() {
  int values[2] = {2, 5};
  long wide[2] = {3, 1};
  std::printf("%d\n", operands<int, small, 4>(2, values, 5));
  std::printf("%d\n", operands<int, large, 4>(2, values, 1));
  std::printf("%d\n", operands<long, small, 2>(3, wide, 7));
  box<int> boxes[2] = {{2, values}, {3, nullptr}};
  box<long> others[2] = {{3, wide}, {1, nullptr}};
  std::printf("%d\n", objects(boxes[0], boxes, 2));
  std::printf("%d\n", objects(others[0], others, 3L));
  std::printf("%d %d\n", shape(3), shape(shapes::square(2)));
  std::printf("%d\n", members(shapes::square(2)));
  std::printf("%d %d\n", loops<int>(3).run(2), loops<long>(2).run(3));
  std::printf("%d\n", sizes(array<int, 3>{{4, 2, 1}}));
}
