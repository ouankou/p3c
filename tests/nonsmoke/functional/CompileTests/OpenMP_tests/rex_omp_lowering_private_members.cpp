// Private and protected members of all kinds in parallel regions of member
// functions. The outlined functions can use what the member functions can.

#include <cstdio>

namespace shapes {

class Base {
protected:
  static int origin(int number) { return number + 1; }
  int offset = 2;
};

class Other {
  static int secret(int number) { return number + 3; }
  friend class Shape;
};

class Shape : Base {
  static int plain(int number) { return number + 4; }
  template <typename Number> static Number convert(Number number) {
    return number + 5;
  }
  template <int count> static int add(int number) { return number + count; }
  template <int count> static const int constant = count;
  static const int limit = 6;
  enum { small = 7 };
  enum class Kind { round = 8 };
  typedef int Integer;
  struct Point {
    int x;
    static int twice(int number) { return 2 * number; }
    enum { size = 9 };
    struct Name {
      int length;
    };
  };
  template <typename Number> struct Pair {
    Number first, second;
    static Number sum(Number one, Number two) { return one + two; }
  };
  int member = 10;
  int method(int number) { return number + member; }
  int operator()(int number) { return number + 11; }
  operator int() const { return member; }

public:
  int functions(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += plain(number) + convert(number) + add<12>(number) +
           Point::twice(number) + Pair<int>::sum(number, 1);
    return sum;
  }
  int values(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += limit + constant<13> + small + (int)Kind::round + Point::size;
    return sum + number;
  }
  int types(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += Point{number}.x + Pair<Point>{{1}, {number}}.second.x +
           (int)static_cast<Kind>(number) + Integer(number) +
           Point::Name{number}.length + (int)(sizeof(Point) / sizeof(int));
    return sum;
  }
  int objects(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += method(number) + (*this)(number) + (int)*this + member;
    return sum;
  }
  int inherited(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += origin(number) + offset + Other::secret(number);
    return sum;
  }
  int inLambda(int number) {
    int sum = 0;
#pragma omp parallel for num_threads(2) reduction(+ : sum)
    for (int index = 0; index < 4; ++index)
      sum += [](int value) {
        Point point = {value};
        return plain(point.x) + limit;
      }(number + index);
    return sum;
  }
  int separate(int number);
  class Inner;
};

// A nested class can use the private members of the classes around it.
class Shape::Inner {
  int length = 14;

public:
  int run(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += plain(number) + Point{length}.x;
    return sum;
  }
};

int Shape::separate(int number) {
  int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
  sum += Point{number}.x + convert(number);
  return sum;
}

// Everything in this base is private for the code outside of the class.
struct Ring {
  int radius = 16;
  int width() const { return radius + 1; }
};

inline int radiusOf(const Ring *ring) { return ring->radius; }

class Circle : Ring {
public:
  int run(int number) {
    int sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += width() + radius + radiusOf(this);
    return sum + number;
  }
};

} // namespace shapes

template <typename Number> class Box {
  static Number same(Number number) { return number; }
  struct Item {
    Number value;
  };
  Number stored = 15;

public:
  Number run(Number number) {
    Number sum = 0;
#pragma omp parallel num_threads(2) reduction(+ : sum)
    sum += same(number) + Item{number}.value + stored;
    return sum;
  }
};

int main() {
  int number = 3;
  shapes::Shape shape;
  std::printf("functions %d\n", shape.functions(number));
  std::printf("values %d\n", shape.values(number));
  std::printf("types %d\n", shape.types(number));
  std::printf("objects %d\n", shape.objects(number));
  std::printf("inherited %d\n", shape.inherited(number));
  std::printf("lambda %d\n", shape.inLambda(number));
  std::printf("separate %d\n", shape.separate(number));
  std::printf("inner %d\n", shapes::Shape::Inner().run(number));
  std::printf("base %d\n", shapes::Circle().run(number));
  std::printf("template %d %.1f\n", Box<int>().run(number),
              Box<double>().run(0.5));
  return 0;
}
