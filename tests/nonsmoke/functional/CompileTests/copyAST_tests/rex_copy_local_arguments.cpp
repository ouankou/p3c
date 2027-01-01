// The names of these instances lead to variables of a function.  The copy
// reaches the names before the function.
namespace lib {
template <typename T, typename Compare> struct ordered {
  Compare compare;
  T first(T left, T right) const { return compare(left, right) ? left : right; }
  typedef T value_type;
};
} // namespace lib

int main() {
  auto greater = [](int left, int right) { return left > right; };
  lib::ordered<int, decltype(greater)> numbers{greater};
  lib::ordered<int, decltype(greater)>::value_type first = numbers.first(3, 4);
  struct Point {
    int x;
  } point = {5};
  auto left = [](const Point &a, const Point &b) { return a.x < b.x; };
  auto *points = new lib::ordered<Point, decltype(left)>{left};
  first += points->first(point, Point{6}).x;
  delete points;
  return first - 9;
}
