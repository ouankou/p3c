// The types of function pointers and pointers to members name classes and
// return types. The outlined functions are outside of the namespace.
#include <cstdio>

namespace shapes {
struct Point {
  int x;
  int add(int amount) { return x + amount; }
};
enum Color { red, green };
template <class T> struct Box {
  T content;
};

Point make(int x) {
  Point point = {x};
  return point;
}
Box<Point> wrap(Point point) {
  Box<Point> box = {point};
  return box;
}
Point &same(Point &point) { return point; }
Color paint(int x) { return x != 0 ? green : red; }
int measure(Point point) { return point.x; }

int captured() {
  int Point::*member = &Point::x;
  int (Point::*function)(int) = &Point::add;
  Point (*create)(int) = make;
  Color (*color)(int) = paint;
  int (*size)(Point) = measure;
  Point point = {3};
  int result = 0;
#pragma omp parallel shared(result, point, member, function, create, color,    \
                                size) num_threads(2)
#pragma omp single
  result = point.*member + (point.*function)(1) + create(5).x + color(1) +
           size(point);
#pragma omp parallel firstprivate(point, member, function, create, color,      \
                                      size) reduction(+ : result)              \
    num_threads(2)
#pragma omp single
  result += point.*member + (point.*function)(1) + create(5).x + color(1) +
            size(point);
  return result;
}

int declared() {
  Point point = {3};
  int result = 0;
#pragma omp parallel shared(result, point) num_threads(2)
#pragma omp single
  {
    Point (*create)(int) = make;
    Box<Point> (*box)(Point) = &wrap;
    Point &(*reference)(Point &) = same;
    Point (*table[2])(int) = {make, make};
    typedef Point (*Creator)(int);
    Creator creator = make;
    Point (*(*nested)(int))(int) = [](int) { return &make; };
    Color (*color)(int) = paint;
    int Point::*member = &Point::x;
    int (Point::*function)(int) = &Point::add;
    Point (*(Point::*none))(int) = nullptr;
    result = create(1).x + box(point).content.x + reference(point).x +
             table[1](2).x + creator(4).x + nested(1)(5).x + color(0) +
             point.*member + (point.*function)(1) + (none != nullptr);
  }
  return result;
}
} // namespace shapes

int main() {
  std::printf("%d %d\n", shapes::captured(), shapes::declared());
  return 0;
}
