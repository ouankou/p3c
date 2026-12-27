// A friend declaration can name a type: a type parameter, a member of one, or
// a specialization of a template template parameter.

struct reader {
  template <class T> static int read(const T &from) { return from.value; }
};

struct names {
  typedef reader type;
  struct inner {
    template <class T> static int read(const T &from) { return from.value + 1; }
  };
};

template <class T> struct opener {
  template <class U> static int read(const U &from) { return from.value + 2; }
};

template <class T> struct special;
template <> struct special<char> {
  template <class U> static int read(const U &from) { return from.value + 3; }
};

template <class T> class box {
  int value;
  friend T;

public:
  explicit box(int v) : value(v) {}
};

template <class Names> class named {
  int value;
  friend typename Names::type;
  friend struct Names::inner;

public:
  explicit named(int v) : value(v) {}
};

template <template <class> class P> class opened {
  int value;
  friend struct P<int>;
  friend struct special<char>;

public:
  explicit opened(int v) : value(v) {}
};

int main() {
  box<reader> first(1);
  named<names> second(2);
  opened<opener> third(3);
  return reader::read(first) - 1 + reader::read(second) - 2 +
         names::inner::read(second) - 3 + opener<int>::read(third) - 5 +
         special<char>::read(third) - 6;
}
