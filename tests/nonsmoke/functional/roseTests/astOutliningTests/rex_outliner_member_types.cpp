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

template <class T> static int size() { return sizeof(T); }

namespace boxes {
template <class T> struct Holder {
  T held;
};
template <class T> struct Pair {
  typedef T Second;
  struct Item {
    T value;
    T next() { return value + 1; }
  };
  enum Kind { none, some = 2 };
  T number;

  int variables() {
    int result = 0;
#pragma rose_outline
    {
      Item item = {number}, items[2] = {{1}, {number}}, &reference = item;
      const Item *pointer = &item;
      Kind kind = some;
      typedef Item Local;
      typedef Second (*Function)(Second);
      Local local = {3};
      Function function = nullptr;
      for (Item &each : items)
        result += each.value;
      for (Second index = 0; index < number; ++index)
        ++result;
      result += reference.value + pointer->value + kind + local.value +
                (function == nullptr);
    }
    return result;
  }

  int expressions() {
    int result = 0;
#pragma rose_outline
    {
      Item item = {number}, *created = new Item{number};
      Second *numbers = new Second[3]();
      result = Item{number}.next() + Second(2) + (Second)2.5 +
               static_cast<Second>(2.5) +
               reinterpret_cast<Item *>(&item)->value + created->value +
               numbers[1] + (number > 0 ? Second(number) : Second(1)) +
               (sizeof(Item) == sizeof(T)) + (alignof(Item) == alignof(T));
      try {
        throw Item{number};
      } catch (const Item &caught) {
        result += caught.value;
      }
      delete created;
      delete[] numbers;
    }
    return result;
  }

  int arguments() {
    int result = 0;
#pragma rose_outline
    {
      Holder<Item> holder = {{number}};
      Holder<Item *> *pointer = nullptr;
      typename Pair<Second>::Item item = {number};
      typename Pair<Item>::Item nested = {{number}};
      result = holder.held.value + (pointer == nullptr) + item.value +
               nested.value.value + (size<Item>() == sizeof(T));
    }
    return result;
  }

  int functions() {
    int result = 0;
#pragma rose_outline
    {
      Item item = {number};
      Second Item::*member = &Item::value;
      Second (Item::*next)() = &Item::next;
      Second (*twice)(Second) = [](Second value) -> Second {
        return 2 * value;
      };
      Pair<T> (*copy)(Second) = [](Second value) -> Pair<T> { return {value}; };
      result =
          item.*member + (next ? 5 : 0) + twice(number) + copy(number).number;
    }
    return result;
  }
};

static bool in_namespace() {
  Pair<int> pair = {4};
  return pair.variables() == 23 && pair.expressions() == 29 &&
         pair.arguments() == 14 && pair.functions() == 21;
}
} // namespace boxes

int main() {
  shapes::Point point = {7};
  return in_template() && Table().sum(4) == 24 && shapes::move(point) == 27 &&
                 shapes::keywords(5) == 13 && boxes::in_namespace()
             ? 0
             : 1;
}
