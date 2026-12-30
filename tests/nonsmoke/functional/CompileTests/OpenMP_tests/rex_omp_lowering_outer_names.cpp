/* The types of the variables in a region use names that the namespace, class or
   function around it declares.  The outlined function stands in front of it. */
#include <cstdio>

namespace grid {
const int size = 3;
enum { height = 2 };
enum class side { left, right = 2 };
constexpr int twice(int value) { return 2 * value; }
typedef double real;
typedef int (*callback)(int);
int add_one(int value) { return value + 1; }

int bounds(int (*rows)[size], int (&row)[size]) {
  int values[height][twice(1)] = {{1, 2}, {3, 4}};
  int more[static_cast<int>(side::right)] = {5, 6};
  int result = 0;
#pragma omp parallel num_threads(2) firstprivate(values)                       \
    shared(result, more, rows, row)
#pragma omp single
  {
    int own[size] = {1, 2, 3};
    result =
        values[1][0] + more[1] * 10 + rows[1][0] * 100 + row[2] * 1000 + own[2];
  }
  return result;
}

real types(real factor, side kind, callback function) {
  real sum = 0;
#pragma omp parallel for num_threads(2) reduction(+ : sum)                     \
    firstprivate(factor) shared(kind, function)
  for (int i = 0; i < 4; i++)
    sum += factor * function(i) + (kind == side::right);
  return sum;
}

template <typename T> T instance(T first) {
  T values[size] = {first, first + 1}, result = T();
#pragma omp parallel num_threads(2) shared(values, result)
#pragma omp single
  result = values[1];
  return result;
}
} // namespace grid

class table {
  static const int width = 3;
  enum { height = 2 };
  typedef int number;
  number cells[height][width];

public:
  number fill(number factor) {
    number local[height][width], sum = 0, *address = &factor;
#pragma omp parallel for collapse(2) reduction(+ : sum) num_threads(2)         \
    shared(local, address)
    for (int i = 0; i < height; i++)
      for (int j = 0; j < width; j++) {
        cells[i][j] = i * width + j;
        local[i][j] = cells[i][j] * *address;
        sum += local[i][j];
      }
    return sum + local[1][2];
  }
};

template <typename T, int N> struct box {
  static const int count = N + 1;
  T sum(T first) {
    T values[count] = {first, first + 1}, more[count] = {1, 1}, result = T();
#pragma omp parallel for num_threads(2) reduction(+ : result) shared(values)   \
    firstprivate(more)
    for (int i = 0; i < count; i++)
      result += values[i] * more[i];
    return result;
  }
};

struct user {
  static const int length = 2;
  using item = int;
  typedef item row[length];

  item arrays(item *values) {
    typedef item pair[length];
    row own = {values[1], values[0]};
    pair factors = {7, 8};
    item result = 0;
#pragma omp parallel for num_threads(2) reduction(+ : result)
    for (item i = 0; i < length; i++) {
      pair more = {1, 2};
      row copy;
      copy[i] = values[i];
      item *value = &copy[i];
      result += *value * own[i] + factors[i] * more[i];
    }
    return result;
  }

  int run(int value) {
    typedef int number;
    number shared_value = value;
    const number constant = 5;
    int result = 0;
#pragma omp parallel num_threads(2) shared(shared_value, constant, result)
#pragma omp single
    {
      number copy = shared_value;
      result = copy * 10 + constant;
    }
    return result;
  }
};

template <typename T> T local_name(T first, unsigned count) {
  typedef unsigned index;
  const index last = count;
  T result = T();
#pragma omp parallel for num_threads(2) reduction(+ : result)
  for (index i = 0; i < last; i++)
    result += first * i;
  return result;
}

int main() {
  int rows[2][3] = {{1, 2, 3}, {4, 5, 6}};
  std::printf("%d\n", grid::bounds(rows, rows[1]));
  std::printf("%g\n", grid::types(0.5, grid::side::right, grid::add_one));
  std::printf("%d %g\n", grid::instance(3), grid::instance(0.5));
  std::printf("%d\n", table().fill(2));
  std::printf("%d %g\n", box<int, 2>().sum(3), box<double, 1>().sum(0.5));
  std::printf("%d %d\n", user().run(7), user().arrays(rows[0]));
  std::printf("%d %g\n", local_name(2, 4), local_name(0.5, 4));
  return 0;
}
