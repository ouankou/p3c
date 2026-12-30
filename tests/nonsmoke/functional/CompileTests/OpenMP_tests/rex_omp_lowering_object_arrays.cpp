/* The private copy of an array of objects is made by their copy constructor.
   They need neither a default constructor nor an assignment operator. */
#include <cstdio>
#include <string>
#include <vector>

struct counted {
  int copies;
  explicit counted(int first) : copies(first) {}
  counted(const counted &other) : copies(other.copies + 1) {}
  counted &operator=(const counted &) = delete;
};

struct moved {
  int value;
  moved(int first = 0) : value(first) {}
  moved(moved &other) : value(other.value + 10) {}
  moved &operator=(const moved &) = default;
};

int objects() {
  counted grid[2][2] = {{counted(1), counted(2)}, {counted(3), counted(4)}};
  const counted fixed[2] = {counted(5), counted(6)};
  static moved others[2];
  int result = 0;
#pragma omp parallel for num_threads(2) firstprivate(grid, fixed, others)      \
    reduction(+ : result)
  for (int i = 0; i < 2; i++)
    result += grid[i][1].copies * 100 + fixed[i].copies + others[i].value;
  return result;
}

int nested(counted (&view)[2]) {
  int result = 0;
#pragma omp parallel num_threads(2) firstprivate(view) shared(result)
#pragma omp parallel num_threads(1) firstprivate(view) shared(result)
#pragma omp critical
  {
    result = view[1].copies;
    view[0].copies = 50;
  }
  return result * 10 + view[0].copies;
}

int last() {
  moved values[3] = {{1}, {2}, {3}};
#pragma omp parallel num_threads(2)
#pragma omp for firstprivate(values) lastprivate(values)
  for (int i = 0; i < 3; i++) {
    values[i].value += 100;
    if (i == 2)
      values[0].value = values[1].value = 7;
  }
  return values[0].value * 1000 + values[2].value;
}

template <typename T, int N> int instance(T first, T second) {
  T values[N] = {first, second};
  int result = 0;
#pragma omp parallel num_threads(2) firstprivate(values) shared(result)
#pragma omp single
#pragma omp task firstprivate(values) shared(result)
  result =
      static_cast<int>(sizeof(values) / sizeof(T)) * 100 + values[1].copies;
  return result;
}

class hidden {
  int copies;
  hidden(const hidden &other) : copies(other.copies + 1) {}

public:
  hidden(int first) : copies(first) {}
  static int run() {
    hidden values[2] = {{5}, {6}};
    int result = 0;
#pragma omp parallel num_threads(2) firstprivate(values) shared(result)
#pragma omp critical
    result = values[0].copies * 10 + values[1].copies;
    return result;
  }
};

int containers() {
  std::string names[2] = {"ab", "cde"};
  std::vector<int> lists[2] = {std::vector<int>(2, 1), std::vector<int>(1, 3)};
  int result = 0;
#pragma omp parallel for num_threads(2) firstprivate(names, lists)             \
    reduction(+ : result)
  for (int i = 0; i < 2; i++) {
    names[i] += "x";
    lists[i].push_back(4);
    result += static_cast<int>(names[i].size() * 10 + lists[i].size());
  }
  return result * 100 +
         static_cast<int>(names[1].size() * 10 + lists[0].size());
}

// The lowering makes names for its helpers from the names of the arrays.
int names(counted (&a)[2], int a_object, int a_copy) {
  int result = 0, copied[2] = {4, 5}, copied_copy = 6;
#pragma omp parallel num_threads(2) firstprivate(a_object, a, a_copy)          \
    reduction(+ : result)
  result += a[1].copies * 100 + a_object * 10 + a_copy;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(copied, copied_copy) shared(result)
  result += copied[1] * 1000 + copied_copy * 10000;
  return result;
}

int main() {
  counted pair[2] = {counted(1), counted(2)};
  std::printf("%d\n", objects());
  std::printf("%d\n", nested(pair));
  std::printf("%d\n", last());
  std::printf("%d\n", instance<counted, 2>(counted(1), counted(5)));
  std::printf("%d\n", hidden::run());
  std::printf("%d\n", containers());
  std::printf("%d\n", names(pair, 3, 4));
  return 0;
}
