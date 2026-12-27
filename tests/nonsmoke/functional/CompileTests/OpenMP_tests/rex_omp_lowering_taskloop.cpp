// Tasks that run parts of a loop, with objects, members and templates
#include <cstdio>
#include <vector>

struct Sum {
  int total = 0;
  std::vector<int> items{1, 2};

  void run(int n) {
    std::vector<int> copy(items);
#pragma omp parallel num_threads(3)
#pragma omp single
#pragma omp taskloop firstprivate(copy) num_tasks(4)
    for (int i = 0; i < n; i++) {
      copy.push_back(i);
#pragma omp atomic
      total += copy.size() > items.size();
    }
  }
};

template <class T> static T last(const std::vector<T> &items) {
  T result = 0, parts[3] = {0, 0, 0};
#pragma omp parallel num_threads(2) shared(result, parts)
#pragma omp single
#pragma omp taskloop lastprivate(result)
  for (std::size_t i = 0; i < items.size(); ++i) {
    result = items[i];
#pragma omp atomic
    parts[i % 3] += items[i];
  }
  return result * 100 + parts[0] - parts[1] + parts[2];
}

struct Counted {
  int copies = 0;
  Counted() {}
  Counted(const Counted &other) : copies(other.copies + 1) {}
};

int main() {
  Sum sum;
  sum.run(12);
  std::printf("%d %d\n", sum.total, (int)sum.items.size());
  std::printf("%d ", last(std::vector<int>{1, 2, 3, 4, 5, 6, 7}));
  std::printf("%g\n", last(std::vector<double>{1.5, 2.5, 3.5, 4}));

  int seen[6];
  Counted counted;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp taskloop firstprivate(counted) shared(seen)
  for (int i = 0; i < 6; i++)
    seen[i] = counted.copies > 0;
  int number = 0;
  for (int value : seen)
    number += value;

  // A region in a lambda
  auto add = [&](int n) {
#pragma omp taskloop shared(number)
    for (int i = 0; i < n; i++)
#pragma omp atomic
      number += i;
  };
  add(5);
  std::printf("%d\n", number);
  return 0;
}
