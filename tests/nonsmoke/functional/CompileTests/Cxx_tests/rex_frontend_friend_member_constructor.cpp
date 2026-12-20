// A class can befriend another class's constructors, as it befriends any of
// its member functions.  The friend declaration is written in the
// befriending class and belongs to the constructor's own class; it does not
// repeat `explicit`, which only the declaration in that class writes.

namespace N {
struct Point {
  Point();
  explicit Point(int);
  ~Point();
  operator int() const;
  explicit operator bool() const;
  int read() const;
  int value;
};
} // namespace N

class Secret {
  friend N::Point::Point();
  friend N::Point::Point(int);
  friend N::Point::~Point();
  friend N::Point::operator int() const;
  friend N::Point::operator bool() const;
  friend int N::Point::read() const;

  static int seed;

public:
  static int current() { return seed; }
};

int Secret::seed = 3;

N::Point::Point() : value(Secret::seed) {}
N::Point::Point(int extra) : value(Secret::seed + extra) {}
N::Point::~Point() { Secret::seed = 0; }
N::Point::operator int() const { return value + Secret::seed; }
N::Point::operator bool() const { return value > Secret::seed; }
int N::Point::read() const { return value * Secret::seed; }

int main() {
  int total = 0;
  {
    N::Point first;
    N::Point second(2);
    total = static_cast<int>(first) + second.read() +
            static_cast<int>(static_cast<bool>(second));
  }
  return total + Secret::current() - 22;
}
