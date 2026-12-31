/* Loops over iterators, and loops whose index has a type that depends on a
   template parameter. */
#include <cstdio>
#include <deque>
#include <vector>

// It has only the operators that OpenMP needs.
struct cursor {
  const int *position;
  cursor &operator++() {
    ++position;
    return *this;
  }
  bool operator!=(const cursor &other) const {
    return position != other.position;
  }
  long operator-(const cursor &other) const {
    return position - other.position;
  }
  cursor &operator+=(long count) {
    position += count;
    return *this;
  }
};

static int containers(const std::vector<int> &values) {
  std::deque<int> copies(values.begin(), values.end());
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (std::vector<int>::const_iterator it = values.begin(); it != values.end();
       ++it)
    sum += *it;
#pragma omp parallel for schedule(dynamic, 2) reduction(+ : sum)
  for (auto it = copies.begin(); it < copies.end(); it += 3)
    sum += 100 * *it;
#pragma omp parallel for schedule(static, 1) reduction(+ : sum)
  for (auto it = copies.rbegin(); copies.rend() > it; it = it + 2)
    sum += 10000 * *it;
#pragma omp parallel for reduction(+ : sum)
  for (auto it = values.end(); it > values.begin(); it--)
    sum += it[-1];
  return sum;
}

static int cursors(const int *values, int size) {
  const cursor end = {values + size};
  int sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (cursor it = cursor{values}; it != end; ++it)
    sum += *it.position;
  return sum;
}

static int tasks(std::vector<int> &values) {
  int sum = 0;
#pragma omp parallel
#pragma omp single
#pragma omp taskloop grainsize(2)
  for (auto it = values.begin(); it != values.end(); ++it)
    *it += 1;
#pragma omp parallel for reduction(+ : sum) ordered
  for (auto it = values.begin(); it != values.end(); ++it)
#pragma omp ordered
    sum += *it;
  return sum;
}

template <typename T> T indices(T first, T last, T step) {
  T sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (T i = first; i < last; i++)
    sum += i;
#pragma omp parallel for reduction(+ : sum) schedule(guided)
  for (T i = last; i > first; i -= step)
    sum += 2 * i;
  T i, end = 0;
#pragma omp parallel for reduction(+ : sum) lastprivate(i, end)
  for (i = first; i <= last; i = i + step) {
    sum += 3 * i;
    end = i;
  }
#pragma omp parallel for collapse(2) reduction(+ : sum)
  for (T j = last; j >= first + 1; --j)
    for (T k = 0; k != step; k++)
      sum += j * k;
  return sum + i * end;
}

// The type of the index can't have the difference of the bounds.
template <typename T, typename Bound>
long distant(T first, Bound last, T step) {
  long sum = 0;
#pragma omp parallel for reduction(+ : sum)
  for (T i = first; i < last; i += step)
    sum += i + 1L;
#pragma omp parallel for reduction(+ : sum)
  for (T i = last; i > first; i -= step)
    sum += 2L * i + 1;
  return sum;
}

template <typename Container>
typename Container::value_type container(const Container &values) {
  auto sum = typename Container::value_type();
#pragma omp parallel
  {
    auto part = sum;
#pragma omp for
    for (typename Container::const_iterator it = values.begin();
         it != values.end(); ++it)
      part += *it;
#pragma omp for
    for (auto it = values.begin(); it < values.end(); it += 2)
      part += *it;
#pragma omp critical
    sum += part;
  }
  return sum;
}

int main() {
  std::vector<int> values;
  for (int i = 0; i < 12; i++)
    values.push_back(i);
  std::printf("%d\n", containers(values));
  std::printf("%d\n", containers(std::vector<int>()));
  std::printf("%d\n", cursors(values.data(), 12));
  std::printf("%d\n", tasks(values));
  std::printf("%d %u %ld\n", indices<int>(-3, 9, 2), indices<unsigned>(1, 9, 3),
              indices<long>(2, 30, 5));
  std::printf("%ld %ld\n", distant(-2000000000, 2000000000, 250000000),
              distant(5u, 4000000000u, 250000000u));
  // These have no iterations.
  std::printf("%u %d\n", container(std::vector<unsigned>()),
              container(std::deque<int>()));
  std::printf("%d %g\n", container(values),
              container(std::deque<double>{0.5, 1.5, 2.5, 4}));
  return 0;
}
