// The only name of these classes comes from a typedef. An instance of a
// template for such a class has to be written with it.

#include <cstdio>

template <typename T> struct Box {
  T value;
  typedef T type;
  struct Part {
    int number;
  };
  int get() const { return 1; }
  static int twice(int n) { return 2 * n; }
};
template <typename T> struct Box<T[]> {
  T *value;
  static int twice(int n) { return 4 * n; }
};
template <typename T> struct Callback;
template <typename R, typename... Arguments> struct Callback<R(Arguments...)> {
  R (*function)(Arguments...);
  R operator()(Arguments... arguments) const { return function(arguments...); }
  static int count() { return sizeof...(Arguments); }
};

typedef struct {
  int number;
} Item, Alias, *Pointer;
typedef union {
  int number;
  char letter;
} Either;
using Used = struct {
  int number;
};

namespace lib {
typedef struct {
  int number;
  int other;
} Item;
} // namespace lib

extern "C" {
typedef struct {
  int number;
} Linked;
}

class Host {
  typedef struct {
    int number;
  } Hidden;

public:
  static int run() {
    Box<Hidden> box = {{1}};
    return box.value.number + Box<Hidden>::twice(2);
  }
};

int atNamespaceScope() {
  Box<Item> item = {{1}};
  Box<Either> either = {{2}};
  Box<Used> used = {{3}};
  Box<lib::Item> inNamespace = {{4, 5}};
  Box<Linked> linked = {{6}};
  return item.get() + Box<Item>::twice(item.value.number) +
         Box<Alias>::twice(either.value.number) +
         Box<Used>::twice(used.value.number) +
         Box<lib::Item>::twice(inNamespace.value.other) + linked.twice(1) +
         Box<Linked>::twice(linked.value.number);
}

int asPartOfTypes() {
  Item item = {7};
  Box<Pointer> pointer = {&item};
  Box<const Item *const> constant = {&item};
  Box<Item[]> open = {&item};
  Box<Item[2]> closed = {{{1}, {2}}};
  Box<Box<Item>> nested = {{{3}}};
  Callback<int(const Item &, int)> callback = {
      [](const Item &item, int n) { return item.number * n; }};
  return pointer.value->number + Box<Item *>::twice(constant.get()) +
         open.twice(1) + Box<Item[]>::twice(open.value->number) +
         Box<Item[2]>::twice(closed.value[1].number) +
         Box<Box<Item>>::twice(nested.value.value.number) + callback(item, 2) +
         Callback<int(const Item &, int)>::count();
}

int asMembers() {
  typedef struct {
    int number;
  } Local;
  Box<Local>::type local = {8};
  Box<Item>::Part part = {9};
  int (Box<Item>::*get)() const = &Box<Item>::get;
  int (*twice)(int) = &Box<Local>::twice;
  Box<Item> box = {{1}};
  return local.number + part.number + (box.*get)() + twice(3) +
         (int)(sizeof(Box<Item>::Part) / sizeof(int));
}

int main() {
  int failed = 0;
  const auto check = [&](const char *name, int result, int expected) {
    if (result == expected)
      return;
    std::printf("%s: %d instead of %d\n", name, result, expected);
    ++failed;
  };
  check("host", Host::run(), 5);
  check("scope", atNamespaceScope(), 37);
  check("parts", asPartOfTypes(), 7 + 2 + 4 + 28 + 4 + 6 + 14 + 2);
  check("members", asMembers(), 25);
  return failed;
}
