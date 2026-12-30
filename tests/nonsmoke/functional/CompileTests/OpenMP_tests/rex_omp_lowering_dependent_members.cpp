// The friend of a class template uses its private members in a region, where
// their names depend on the template parameter of the friend.
#include <cstdio>

template <class T> class Item {
  T number;
  T twice() const { return 2 * number; }
  Item(const Item &other) : number(other.number + 1) {}
  template <class U> friend U read(U);
  template <class U> friend U follow(Item<U> *);

public:
  explicit Item(T k) : number(k) {}
};

template <class U> U read(U value) {
  Item<U> item(value);
  U result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
  result = item.number * 100 + item.twice();
#pragma omp parallel num_threads(1) firstprivate(item)
  result += item.number * 1000;
  return result;
}

template <class U> U follow(Item<U> *item) {
  U result = 0;
#pragma omp parallel num_threads(2)
#pragma omp single
#pragma omp task shared(result)
  {
    item->number += 1;
    result = item->number * 10 + item->twice();
  }
  return result;
}

int main() {
  Item<int> item(5);
  std::printf("%d %g ", read(3), read(1.5));
  std::printf("%d\n", follow(&item));
  return 0;
}
