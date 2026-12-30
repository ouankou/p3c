// The directive describes the function behind it or the one that it names.
#pragma acc routine seq
int twice(int n) { return 2 * n; }

int thrice(int n);
#pragma acc routine(thrice) seq

namespace library {
double half(double x);
#pragma acc routine(half) vector
#pragma acc routine seq
double quarter(double x);
double eighth(double x);
struct Table {
  static int find(int key);
};
} // namespace library
#pragma acc routine(library::eighth) vector

struct Point {
  int x;

#pragma acc routine seq
  int next() const { return x + 1; }

private:
  int last() const;
#pragma acc routine(last) seq
};

template <typename T> T same(T value);
#pragma acc routine gang
template <typename T> void set(T *list, int count);

int main() {
#pragma acc routine(library::Table::find) seq
  Point point = {1};
  const auto previous = [](int n) { return n - 1; };
#pragma acc routine(previous) seq
#pragma acc parallel copy(point)
  {
    point.x = previous(twice(point.next()));
  }
  return point.x;
}
