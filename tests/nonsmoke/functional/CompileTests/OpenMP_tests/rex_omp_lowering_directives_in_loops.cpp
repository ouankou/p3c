// The index of a lowered loop and the captured variables of a task are
// references in the regions inside them.
#include <cstdio>
#include <vector>

struct Total {
  long value = 0;
  void add(long amount) {
#pragma omp critical
    value += amount;
  }
};

static long nested(int n) {
  long sum = 0;
#pragma omp parallel for num_threads(3) reduction(+ : sum)
  for (int i = 0; i < n; i++) {
    long part = 0;
#pragma omp parallel for num_threads(2) reduction(+ : part)
    for (int j = i; j < n; j++)
      part += i * 10 + j;
    sum += part;
  }
  return sum;
}

static long reductionInTask(int n) {
  long sum = 0;
  int largest = 0;
#pragma omp parallel num_threads(3)
#pragma omp single
#pragma omp task shared(sum, largest)
  {
    int offset = 3;
#pragma omp parallel for num_threads(2) reduction(+ : sum)                     \
    reduction(max : largest)
    for (int i = 0; i < n; i++) {
      sum += i + offset;
      if (i * offset > largest)
        largest = i * offset;
    }
  }
  return sum * 1000 + largest;
}

static long objects(const std::vector<int> &values) {
  Total total;
#pragma omp parallel for num_threads(3)
  for (std::size_t i = 0; i < values.size(); i++) {
    total.add(values[i]);
#pragma omp task shared(total, values)
    total.add(values[i] * 100);
  }
  return total.value;
}

int main() {
  std::printf("%ld %ld %ld\n", nested(9), reductionInTask(9),
              objects({3, 1, 4, 1, 5, 9, 2, 6}));
  return 0;
}
