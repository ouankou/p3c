// `alias` means another namespace inside of `inner`.
#include <cstdio>

namespace first {
int count() { return 1; }
int value = 1;
struct Item {
  int size = 1;
};
template <typename T> struct Box {
  T size = 1;
};
} // namespace first
namespace alias = first;
namespace inner {
namespace alias {
int count() { return 3; }
int value = 3;
struct Item {
  int size = 3;
};
template <typename T> struct Box {
  T size = 3;
};
} // namespace alias

int region() {
  int result = 0;
#pragma omp parallel num_threads(first::count()) reduction(+ : result)
  result += first::count();
  return result;
}

int objects() {
  int result = 0;
  first::Item item;
  first::Box<int> box;
#pragma omp parallel num_threads(1)                                            \
    firstprivate(item, box) if (first::value == 1) reduction(+ : result)
  result += item.size + 10 * box.size;
  return result;
}

template <typename T> T instance() {
  T result = 0;
  first::Box<T> box;
#pragma omp parallel num_threads(1) firstprivate(box) reduction(+ : result)
  result += box.size + first::Box<T>().size;
  return result;
}
} // namespace inner

int main() {
  std::printf("%d\n", inner::region());
  std::printf("%d\n", inner::objects());
  std::printf("%d\n", inner::instance<int>());
  return 0;
}
