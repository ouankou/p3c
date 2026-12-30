/* Tasks copy variables whose types only the class, namespace or function
   around the task can name.  The structure with the copies stands in front. */
#include <cstdio>

struct tree {
  int key;
  tree *left, *right;

  int sum(tree *other) {
    int first = 0, second = 0;
    if (other == nullptr)
      return key;
#pragma omp task firstprivate(other) shared(first)
    first = other->left != nullptr ? sum(other->left) : 0;
#pragma omp task firstprivate(other) shared(second)
    second = other->right != nullptr ? other->right->sum(other->right) : 0;
#pragma omp taskwait
    return first + second + other->key;
  }
};

struct box {
  struct part {
    int value;
  };
  using number = int;
  typedef number row[2];
  enum kind { small, large = 3 };
  part own;

  int types(const number factor, number *address, part &entry, part (&all)[2]) {
    row copies = {address[1], address[0]};
    kind size = large;
    int result = 0;
#pragma omp task firstprivate(factor, address, copies, size, entry, all)       \
    shared(result)
    {
      result = factor + *address * 10 + copies[0] * 100 + size * 1000 +
               entry.value * 10000 + all[1].value * 100000 + own.value;
      entry.value = all[1].value = 50;
    }
#pragma omp taskwait
    return result + entry.value + all[1].value;
  }

  int local(int value) {
    typedef int pair[2];
    pair values = {value, value + 1};
    int result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task firstprivate(values) shared(result)
    result = values[0] * 10 + values[1];
    return result;
  }
};

namespace shapes {
const int size = 2;
struct point {
  double x, y;
};
typedef point line[size];

template <typename T> T length(T scale) {
  struct step {
    T value;
  };
  line ends = {{1, 2}, {4, 6}};
  step own = {scale}, &same = own;
  T result = T();
#pragma omp task firstprivate(ends, same) shared(result)
  {
    same.value += 1;
    result =
        same.value * (ends[1].x - ends[0].x + ends[size - 1].y - ends[0].y);
  }
#pragma omp taskwait
  return result * 10 + own.value;
}
} // namespace shapes

template <typename T> class list {
  struct node {
    T value;
    node *next;
  };
  node last, first;

public:
  list(T one, T two) : last(), first() {
    last.value = two;
    first.value = one;
    first.next = &last;
  }
  T sum() {
    T result = T();
#pragma omp parallel num_threads(2)
#pragma omp single
    for (node *position = &first; position != nullptr;
         position = position->next)
#pragma omp task firstprivate(position) shared(result)
#pragma omp critical
      result += position->value;
    return result;
  }
};

class hidden {
  int value;
  hidden(const hidden &other) : value(other.value + 1) {}

public:
  hidden(int first = 0) : value(first) {}
  int run() {
    hidden values[2] = {1, 2}, single = 5;
    int result = 0;
#pragma omp task firstprivate(values, single) shared(result)
    result = values[1].value * 100 + single.value * 10 + value;
#pragma omp taskwait
    return result;
  }
};

int main() {
  tree leaf = {4, nullptr, nullptr}, other = {5, nullptr, nullptr};
  tree root = {1, &leaf, &other};
  std::printf("%d\n", root.sum(&root));
  box::part parts[2] = {{1}, {2}}, part = {4};
  int numbers[2] = {5, 6};
  box item = {{7}};
  std::printf("%d %d\n", item.types(3, numbers, part, parts), item.local(8));
  std::printf("%g %d\n", shapes::length(0.5), shapes::length(2));
  std::printf("%g %d\n", list<double>(0.5, 2).sum(), list<int>(3, 4).sum());
  std::printf("%d\n", hidden(7).run());
  return 0;
}
