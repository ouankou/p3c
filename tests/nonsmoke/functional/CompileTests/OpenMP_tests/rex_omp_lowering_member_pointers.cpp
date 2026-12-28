// Regions that use objects through pointers to members
#include <cstdio>

namespace n {
struct in {
  int v;
};
} // namespace n

struct out {
  n::in part;
  n::in other;
  int values[4];
  int sum() const { return part.v + other.v; }
  void add(int x) { part.v += x; }
};

namespace m {
struct out {
  n::in part;
};

int read(int x) {
  n::in(::out::*first) = &::out::part;
  n::in out::*second = &out::part;
  ::out a = {{x}, {2}, {}};
  out b = {{x}};
  out *pointer = &b;
  int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r) firstprivate(first)
  {
    n::in(::out::*copy) = first;
    r += (a.*copy).v + (b.*second).v;
    first = &::out::other;
    r += 10 * (a.*first).v + 100 * (pointer->*second).v;
  }
  return r;
}
} // namespace m

template <typename T> int readMember(T(::out::*member)) {
  ::out a = {{3}, {2}, {}};
  int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
  r += (a.*member).v;
  return r;
}

int write(int count) {
  out a = {};
  out *pointer = &a;
  int (out::*values)[4] = &out::values;
#pragma omp parallel for num_threads(2)
  for (int i = 0; i < count; ++i)
    (a.*values)[i] = i + (pointer->*values)[i];
  int r = 0;
  for (int i = 0; i < count; ++i)
    r = r * 10 + a.values[i];
  return r;
}

int call() {
  out a = {{3}, {4}, {}};
  int (out::*sum)() const = &out::sum;
  void (out::*add)(int) = &out::add;
  int r = 0;
#pragma omp parallel num_threads(2) reduction(+ : r)
  {
#pragma omp critical
    (a.*add)(5);
#pragma omp barrier
    r += (a.*sum)();
#pragma omp barrier
#pragma omp single
#pragma omp task firstprivate(add)
    ((&a)->*add)(1);
  }
  return r * 100 + a.part.v;
}

int main() {
  std::printf("%d %d %d\n", m::read(4), readMember(&out::other),
              readMember(&out::part));
  std::printf("%d %d\n", write(4), call());
}
