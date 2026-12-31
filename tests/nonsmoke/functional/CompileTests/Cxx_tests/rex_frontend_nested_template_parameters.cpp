// Template template parameters whose own parameters have default arguments or
// name each other.

template <class Item> struct Allocator {
  int size() const { return sizeof(Item); }
};
struct Small {
  char data;
};
template <class Item = int> struct One {
  Item item = Item(3);
};
template <class Item, class Memory = Allocator<Item>> struct List {
  Item first = Item(4);
  Memory memory;
};
template <class Item, class Pointer = Item *, class Double = Pointer *>
struct Three {
  Item item = Item(5);
  Pointer pointer = &item;
  Double both = &pointer;
};
template <int size, int next = size + 1> struct Sizes {
  static const int sum = size + next;
};
template <class Item, Item value = Item(6)> struct Constant {
  static const Item number = value;
};

// The default is a class, a type of a namespace, or an outer parameter.
template <template <class = int> class Box> struct Unnamed {
  Box<> box;
  Box<> *pointer = &box;
  int get() const { return pointer->item; }
};
template <template <class Item = Small> class Box> struct Class {
  int get() const { return sizeof(Box<>); }
};
namespace types {
typedef long Number;
template <template <class = Number, int = sizeof(Number)> class Box>
struct Named {
  int get() const { return Box<>::number; }
};
template <class Item, int size> struct Pair {
  static const int number = sizeof(Item) + size;
};
} // namespace types
template <class Outer, template <class = Outer> class Box> struct Around {
  Box<> box;
  int get() const { return box.item; }
};

// The parameters name each other.
template <class Item,
          template <class Element, class = Allocator<Element>> class Container>
struct Holder {
  Container<Item> container;
  int get() const { return container.first + container.memory.size(); }
};
template <
    template <class Item, class Pointer = Item *, class = Pointer *> class Box>
struct Chain {
  Box<int> box;
  int get() const { return **box.both; }
};
template <template <int size, int next = size + 1> class Box> struct Numbers {
  int get() const { return Box<7>::sum; }
};
template <template <class Item, Item value = Item(6)> class Box> struct Values {
  int get() const { return Box<int>::number + Box<long, 8>::number; }
};
template <template <class Item, Item value> class Box, class Item, Item value>
struct Exact {
  int get() const { return Box<Item, value>::number; }
};

// Other templates
template <class Item,
          template <class Element, class = Allocator<Element>> class Container>
int size(const Container<Item> &container) {
  return container.memory.size();
}
template <template <class = int> class Box> int variable = Box<>().item;
template <template <class = int> class Box> using Alias = Box<>;
struct Members {
  template <template <class = int> class Box> int get() const {
    return Box<>().item;
  }
  template <template <class Item, class = Item *> class Box> struct Inner {
    int item = sizeof(Box<char>);
  };
};
template <template <class = int> class Box, class Item> struct Chosen {
  int item = 9;
};
template <template <class = int> class Box> struct Chosen<Box, int> {
  int item = Box<>().item + 7;
};
template <template <class Item, class = Item *> class Box> struct Later;
template <template <class Item, class> class Box> struct Later {
  int item = sizeof(Box<char, char>);
};

template <class First, class Second = First *> struct Two {
  First first;
  Second second;
};

int main() {
  int failures = 0;
  failures += Unnamed<One>().get() != 3;
  failures += Class<One>().get() != 1;
  failures += types::Named<types::Pair>().get() != 2 * sizeof(long);
  failures += Around<long, One>().get() != 3;
  failures += Holder<int, List>().get() != 4 + sizeof(int);
  failures += Chain<Three>().get() != 5;
  failures += Numbers<Sizes>().get() != 15;
  failures += Values<Constant>().get() != 14;
  failures += Exact<Constant, int, 2>().get() != 2;
  failures += size(List<int>()) != sizeof(int);
  failures += variable<One> != 3;
  failures += Alias<One>().item != 3;
  failures += Members().get<One>() != 3;
  failures += Members::Inner<Two>().item != sizeof(Two<char>);
  failures += Chosen<One, long>().item != 9;
  failures += Chosen<One, int>().item != 10;
  failures += Later<Two>().item != 2;
  return failures;
}
