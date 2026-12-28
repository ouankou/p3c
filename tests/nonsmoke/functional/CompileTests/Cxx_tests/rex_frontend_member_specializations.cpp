// Explicit specializations of the members of a class template are written in
// the source, although their class is an instantiation.

int three() { return 3; }

template <typename T> struct box {
  struct part {
    int other;
  };
  struct later;
  union data;
  int size();
  int count();
  enum { zero };
};

template <> struct box<int>::part {
  static int count;
  int value = 1;
  int get() { return value; }
  int defined_outside();
  template <typename U> U convert(U u) { return u; }
  using type = int;
  enum { two = 2 };
  struct nested {
    int value = 4;
    int get();
  };
};
int box<int>::part::count = 5;
int box<int>::part::defined_outside() { return value + two; }
int box<int>::part::nested::get() { return value; }

template <> struct box<char>::later : box<int>::part {
  later() { value = 6; }
};
template <> union box<int>::data {
  int number;
  char text[sizeof(int)];
};

// The bodies of member functions can declare names of their own.
template <> int box<int>::size() {
  struct local {
    int value = 7;
    int get() { return value; }
  };
  enum { eight = 8 };
  using ::three;
  return local().get() + eight + three();
}
template <> inline int box<int>::count() {
  auto next = [](int x) { return x + 1; };
  return next(zero);
}

// Specializations of members of a nested class
template <typename T> struct table {
  struct row {
    static int count;
    int size() { return 1; }
  };
};
template <> int table<int>::row::size() { return 12; }
template <> int table<int>::row::count = 13;

int main() {
  box<int>::part part;
  box<int>::part::type one = part.convert(1);
  if (one != 1 || part.get() != 1 || part.defined_outside() != 3 ||
      part.count != 5 || box<int>::part::nested().get() != 4)
    return 1;
  box<int>::data data = {9};
  if (box<char>::later().get() != 6 || data.number != 9)
    return 2;
  if (box<int>().size() != 18 || box<int>().count() != 1)
    return 3;
  table<int>::row row;
  if (row.size() != 12 || row.count != 13)
    return 4;
  if (table<char>::row().size() != 1)
    return 5;
  box<long>::part other = {10};
  return other.other != 10;
}
