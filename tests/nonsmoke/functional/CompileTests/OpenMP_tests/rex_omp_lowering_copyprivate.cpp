// A copyprivate variable of a class type is assigned, also through a reference.
#include <cstdio>
#include <omp.h>

struct Counted {
  int value, assignments;
  Counted(int value = 0) : value(value), assignments(0) {}
  Counted(const Counted &other)
      : value(other.value), assignments(other.assignments) {}
  Counted &operator=(const Counted &other) {
    value = other.value;
    assignments = other.assignments + 1;
    return *this;
  }
};

static void broadcast(Counted &object, int &&number) {
#pragma omp single copyprivate(object, number)
  {
    object.value = 30;
    number = 4;
  }
}

int main() {
  Counted object(1), row[2] = {Counted(1), Counted(2)};
  int sum = 0;
  omp_set_dynamic(0);
#pragma omp parallel num_threads(4) firstprivate(object, row) shared(sum)
  {
#pragma omp single copyprivate(object, row)
    {
      object = Counted(7);
      row[1] = Counted(3);
    }
#pragma omp critical
    sum += object.value + 100 * (object.assignments > 0) + row[0].value +
           row[1].value;
    int number = 0;
    broadcast(object, static_cast<int &&>(number));
#pragma omp critical
    sum += object.value * number;
  }
  std::printf("%d %d\n", sum, object.value);
  return 0;
}
