// Clauses that call member functions. A qualified name calls exactly the
// function of that class.
#include <stdio.h>
namespace library {
struct Table {
  static int find(int key) { return key + 1; }
};
template <typename T> struct Box {
  static int size(int n) { return n + static_cast<int>(sizeof(T)); }
  int twice(int n) {
    int result = 0;
#pragma omp parallel num_threads(size(n)) reduction(+ : result)
    result += 1;
    return result;
  }
};
} // namespace library
int find(int) { return 1; }
struct Base {
  virtual ~Base() {}
  virtual int size(int n) const { return n; }
  static int limit(int n) { return n; }
};
struct Derived : Base {
  int size(int n) const override { return n + 1; }
  static int limit(int n) { return n + 1; }
  int count(int n) const {
    int result = 0;
#pragma omp parallel num_threads(Base::size(n)) reduction(+ : result)
    result += 1;
#pragma omp parallel num_threads(size(n)) reduction(+ : result)
    result += 10;
#pragma omp parallel num_threads(Base::limit(n)) reduction(+ : result)
    result += 100;
#pragma omp parallel num_threads(this->size(n)) reduction(+ : result)
    result += 1000;
    return result;
  }
};
struct Last : Derived {
  int size(int n) const override { return n + 2; }
  int count(int n) const {
    int result = 0;
#pragma omp parallel num_threads(Derived::size(n)) reduction(+ : result)
    result += 1;
#pragma omp parallel num_threads(Base::size(n)) reduction(+ : result)
    result += 10;
    return result;
  }
};
struct Other : Derived {
  int more(int n) const {
    int result = 0;
#pragma omp parallel num_threads(Derived::size(n)) reduction(+ : result)
    result += 1;
#pragma omp parallel num_threads(size(n)) reduction(+ : result)
    result += 10;
    return result;
  }
};
struct Top : Other {
  int size(int n) const override { return n + 3; }
};
int main() {
  int result = 0;
#pragma omp parallel num_threads(library::Table::find(2)) reduction(+ : result)
  result += 1;
#pragma omp parallel num_threads(find(2)) reduction(+ : result)
  result += 10;
#pragma omp parallel num_threads(Base::limit(2)) reduction(+ : result)
  result += 100;
  printf("%d %d %d %d %d %d\n", result, Derived().count(2),
         Last().Derived::count(2), Last().count(2), Top().more(2),
         library::Box<char>().twice(2));
  return 0;
}
