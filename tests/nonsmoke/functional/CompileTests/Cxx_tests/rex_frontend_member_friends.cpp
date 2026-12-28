// Friends that are members of a class template's specializations.  Their bodies
// are instantiated from the template, which is written behind the friends.

static int alive = 0;

template <typename T> struct table {
  explicit table(T value);
  ~table();
  int get(int column);
  int first() const;
  static int count(int);
  operator int();
  template <typename U> int convert(U u) { return u; }
  struct row {
    int size(int rows);
    struct cell {
      T content();
    };
  };
  int unused();
};

class owner {
  friend int table<int>::get(int written);
  friend int table<int>::first() const;
  friend int table<int>::count(int);
  friend table<int>::table(int);
  friend table<int>::~table();
  friend table<int>::operator int();
  friend int table<int>::row::size(int);
  int friend table<int>::row::cell::content();
  friend int table<int>::unused();
  static int value;
};
int owner::value = 1;

// Another class with the same friends
class second {
  friend int table<int>::get(int);
  friend auto table<int>::row::size(int written) -> int;
  friend int table<long>::get(int), table<char>::get(int);
  static const int value = 10;
};

template <typename T> table<T>::table(T value) { alive += value; }
template <typename T> table<T>::~table() { --alive; }
template <typename T> int table<T>::get(int column) {
  return owner::value + second::value + column;
}
template <typename T> int table<T>::first() const { return owner::value; }
template <typename T> int table<T>::count(int n) { return owner::value * n; }
template <typename T> table<T>::operator int() { return owner::value + 3; }
template <typename T> int table<T>::row::size(int rows) {
  return owner::value + second::value * rows;
}
template <typename T> T table<T>::row::cell::content() {
  return owner::value + 5;
}

// Members of an ordinary class
struct row {
  row() {}
  row(int);
  int size(int rows);
  int count() const;
  int value = 2;
};
namespace app {
class third {
  friend int ::row::size(int), row::count() const;
  friend row::row(int);
  static const int value = 100;
};
class fourth {
  friend int row::size(int written);
  static const int value = 1000;
};
} // namespace app
row::row(int n) : value(app::third::value + n) {}
int row::size(int rows) {
  return app::third::value + app::fourth::value * rows;
}
int row::count() const { return app::third::value; }

// A friend that names a specialized member
template <typename T> struct pair {
  int first() { return 1; }
  int last();
};
template <> int pair<int>::first() { return 2; }
template <> int pair<int>::last();
class fifth {
  friend int pair<int>::first();
  friend int pair<int>::last();
};

// Specializations that share one declaration
template <typename T> int next(T t) { return t + 1; }
template <typename T> struct cell {
  int get();
  int same(int first);
};
struct sixth {
  friend int next<int>(int), // the first
      next<long>(long);
  friend int cell<int>::get(),
#if 1
      cell<long>::get(),
#endif
      cell<char>::same(int), next<unsigned>(unsigned);
  int value = 1;
};
template <typename T> int cell<T>::get() { return sixth().value; }
template <typename T> int cell<T>::same(int first) { return first; }

int main() {
  {
    table<int> t(1);
    if (t.get(1) != 12 || t.first() != 1 || table<int>::count(4) != 4 ||
        t != 4 || alive != 1)
      return 1;
    if (table<int>::row().size(2) != 21 ||
        table<int>::row::cell().content() != 6)
      return 2;
  }
  if (row(3).value != 103 || row().size(2) != 2100 || row().count() != 100)
    return 3;
  if (next(1) != 2 || next(1L) != 2 || next(1u) != 2 ||
      cell<int>().get() != 1 || cell<char>().same(5) != 5)
    return 4;
  return pair<int>().first() + pair<char>().first() - 3 + alive;
}
