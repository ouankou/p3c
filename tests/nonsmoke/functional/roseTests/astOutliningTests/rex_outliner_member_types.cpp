// The types of a block's variables belong to a class or namespace around the
// block.

template <class T> struct Box {
  struct Guard {
    T held;
    T get() const { return held; }
  };
  T value;
  void put(T number) {
    Guard guard = {number};
#pragma rose_outline
    {
      value = guard.get();
    }
  }
};

static bool in_template() {
  Box<int> box = {0};
  box.put(5);
  return box.value == 5;
}

class Table {
public:
  struct Entry {
    int key;
  };
  enum { size = 3 };

  int sum(int first) {
    Entry entry = {first};
    int values[size] = {1, 2, 3}, result = 0;
#pragma rose_outline
    {
      for (int i = 0; i < size; i++)
        result += values[i] * entry.key;
    }
    return result;
  }
};

namespace shapes {
struct Point {
  int x;
};
const int count = 2;
static int move(Point point) {
  Point points[count] = {{1}, {2}};
  int result = 0;
#pragma rose_outline
  {
    result = points[1].x * 10 + point.x;
  }
  return result;
}

// The keywords in front of the names
enum Color { red, green };
static int keywords(int number) {
  int result = 0;
#pragma rose_outline
  {
    struct Point point = {number};
    struct Point points[count] = {{1}, {2}}, *pointer = &point;
    enum Color color = green;
    for (struct Point &each : points)
      result += each.x;
    result += pointer->x + color + static_cast<int>(sizeof(struct Point));
  }
  return result;
}
} // namespace shapes

int main() {
  shapes::Point point = {7};
  return in_template() && Table().sum(4) == 24 && shapes::move(point) == 27 &&
                 shapes::keywords(5) == 13
             ? 0
             : 1;
}
