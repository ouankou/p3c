// A constructor can initialize a pack of base classes with one initializer.

struct tag {};

template <int I, class T> struct leaf {
  T value;
  leaf() : value(I) {}
  leaf(T initial) : value(initial) {}
  leaf(T initial, T extra) : value(initial + extra) {}
};

template <class... Bases> struct all : Bases... {
  int count;

  all() : Bases()..., count(sizeof...(Bases)) {}
  all(const Bases &...bases) : Bases(bases)..., count(0) {}
  template <class T>
  all(tag, T value) : Bases(value, 1)..., count(int(value)) {}
  template <class... Args>
  all(tag, tag, Args... args) : Bases{args}..., count(sizeof...(args)) {}
};

template <class First, class... Rest> struct split : First, virtual Rest... {
  split(int value) : First(value), Rest(value)... {}
};

typedef leaf<1, int> one;
typedef leaf<2, long> two;

// Defined outside of the class
template <class... Bases> struct later : Bases... {
  later(int value);
};
template <class... Bases>
later<Bases...>::later(int value) : Bases(value, value)... {}

int main() {
  all<one, two> defaults;
  all<one, two> copies(one(5), two(6));
  all<one, two> values(tag(), 3);
  all<one, two> packs(tag(), tag(), 7, 8L);
  later<> none(1);
  split<one, two> parts(4);
  later<one, two> outside(2);
  return defaults.one::value - 1 + defaults.two::value - 2 + defaults.count -
         2 + copies.one::value - 5 + copies.two::value - 6 + values.one::value -
         4 + values.two::value - 4 + values.count - 3 + packs.one::value - 7 +
         packs.two::value - 8 + packs.count - 2 + sizeof(none) - 1 +
         parts.one::value - 4 + parts.two::value - 4 + outside.one::value - 4 +
         outside.two::value - 4;
}
