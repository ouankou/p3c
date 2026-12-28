// The lowering together with the unparser's token mode, which copies the
// unchanged parts of the program from the source.
#include <cstdio>
#include <stdexcept>
#include <vector>

template <class T> T sum_of(int n, const T *data) {
  T r = 0;
#pragma omp parallel for num_threads(2) reduction(+ : r)
  for (int i = 0; i < n;   i++)
    r += data[i];
  return r;
}

template <class T> T unchanged(T   value) { return   value; }

// An explicit specialization is written in the source.
template <class T> struct holder_of {
  static T run(T value) { return value; }
};
template <> struct holder_of<char> {
  static int run(char value) {
    int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
    r += value;
    return   r;
  }
};
template <class T> int kind(T) { return 0; }
template <> int kind<int>(int value) {
  int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
  r += value;
  return   r;
}

namespace space {
int number = 3;
#pragma omp threadprivate(number)
int other(int   x) { return   x; } // This comment stays.

int twice(int n) {
#pragma omp parallel num_threads(2)
#pragma omp single
  n *= 2;
  return n;
}
} // namespace space

struct box {
  int n   =   3;
  int run() {
    int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
    r += n;
    return r;
  }
  int plain() { return   n; }
};

// The hidden variables of a range-based loop move with the region.
static int range(const std::vector<int> &values) {
  int total = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  {
#pragma omp task shared(total, values)
    {
      for (const int &value : values)
        total += value;
    }
#pragma omp taskwait
  }
  return total;
}

static int handlers(int n) {
  int r = 0;
  try {
    throw n;
  } catch (int value) {
#pragma omp parallel num_threads(2) shared(r)
#pragma omp critical
    r += value;
  } catch (...) {
    r = -1;
  }
#pragma omp parallel num_threads(2) shared(r)
  {
    try {
      throw std::runtime_error("expected");
    } catch (const std::exception &) {
#pragma omp critical
      r += 10;
    } catch (...) {
      r = -1;
    }
  }
  return r;
}

static int lambdas() {
  int r = 0, add = 100;
#pragma omp parallel num_threads(2) shared(r, add)
#pragma omp single
  {
    int i = 3;
    auto convert = [i, &add](auto value) { return i + add + value; };
    r = convert(1) + static_cast<int>(convert(2L));
  }
  return r;
}

// The parameters of the template are copied to the generated function.
template <int... values> struct list {};
template <template <int...> class L> struct holder {};
template <template <template <int...> class> class H>
int nested_parameters(H<list> *) {
  int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
  r += 2;
  return r;
}

int main() {
  double d[3] = {1, 2, 3};
  int i[3] = {4, 5, 6};
  box b;
  std::printf("%g %d %d\n", sum_of(3, d), sum_of(3, i), unchanged(7));
  std::printf("%d %d\n", holder_of<int>::run(1), holder_of<char>::run(2));
  std::printf("%d %d\n", kind(1.5), kind(4));
  std::printf("%d %d\n", space::number, space::other(1));
  std::printf("%d %d %d\n", space::twice(4), b.run(), b.plain());
  std::printf("%d %d %d\n", range({1, 2, 3}), handlers(4), lambdas());
  std::printf("%d\n", nested_parameters(static_cast<holder<list> *>(nullptr)));
}
