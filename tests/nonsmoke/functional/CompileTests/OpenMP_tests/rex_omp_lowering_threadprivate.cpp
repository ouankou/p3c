#include <cstdio>

class counter {
  static int value, other;
  // A directive between private members
#pragma omp threadprivate(value)
public:
  static int step() {
    ++other;
    return ++value;
  }
  static int total() { return other; }
};

int counter::value = 2, counter::other = 1;

namespace space {
extern int n;
#pragma omp threadprivate(n)
} // namespace space

int space::n = 5;

template <typename T> struct box {
  static T value;
#pragma omp threadprivate(value)
};

template <typename T> T box<T>::value = 7;

static int members() {
  int sum = 0;
#pragma omp parallel num_threads(3) reduction(+ : sum)
  {
    space::n++;
    box<int>::value++;
#pragma omp critical
    sum += counter::step();
    sum += space::n + box<int>::value;
  }
  return sum * 10 + counter::total();
}

namespace {
struct shape {
  int width, height;
};

int count(int step) {
  static shape one = {1, 2};
  static int own = 3;
#pragma omp threadprivate(own, one)
  static thread_local int other = 4;
  struct user {
    static int get() { return ++own; }
  };
  int sum = 0;
#pragma omp parallel num_threads(3) reduction(+ : sum) copyin(own, one)
  {
    other = 4;
    own += step;
    other += step;
    one.width += step;
    sum += own + other + one.width * one.height;
    sum += user::get();
  }
  return sum;
}
} // namespace

namespace outer {
struct worker {
  int step;
  int run() const;
};

int worker::run() const {
  static int own = 6;
#pragma omp threadprivate(own)
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum) copyin(own)
  sum += own += step;
  return sum;
}

// Blocks can declare variables that are defined elsewhere.
inline int elsewhere() {
  extern thread_local int first;
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += first;
  return sum;
}

int both() {
  extern thread_local int first, second;
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += first * second;
  return sum;
}

extern thread_local int second;
int again() {
  extern thread_local int second;
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += second;
  return sum;
}

thread_local int first = 3, second = 2;
} // namespace outer

int main() {
  outer::first = 5;
  outer::second = 4;
  std::printf("%d\n", members());
  std::printf("%d\n", count(1));
  std::printf("%d\n", count(2));
  outer::worker w = {5};
  std::printf("%d\n", w.run());
  std::printf("%d\n", w.run());
  std::printf("%d %d %d\n", outer::elsewhere(), outer::both(), outer::again());
  return 0;
}
