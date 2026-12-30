// Friends that name specializations of function templates, and members of an
// instance of a class template.  Some are specialized in front of the friend,
// some behind it, and one has no specialization.

namespace shapes {
template <class T> int count(T);
} // namespace shapes
template <> int shapes::count<short>(short);
template <> int shapes::count<long>(long) { return 2; }

template <class T> struct Box {
  int number;
  Box() : number(10) {}
  int get() const { return 11; }
  int set() { return 12; }
  static int make() { return 13; }
  struct Inner {
    int go() { return 14; }
  };
  struct Other {
    int go() { return 15; }
  };
};
template <> int Box<char>::set();

class Holder {
  int hidden = 5;
  template <class T> friend int shapes::count(T);
  friend int shapes::count<int>(int);
  friend int shapes::count<short>(short);
  friend int shapes::count<long>(long);
  friend int shapes::count<char>(char);
  friend int shapes::count<>(bool);
  friend Box<char>::Box();
  friend int Box<char>::get() const;
  friend int Box<char>::set();
  friend int Box<char>::make();
  friend int Box<char>::Inner::go();
  friend struct Box<char>::Other;
};

template <class T> int shapes::count(T) { return Holder().hidden; }
template <> int shapes::count<short>(short) { return Holder().hidden + 1; }
template <> int shapes::count<char>(char) { return Holder().hidden + 2; }
template <> int shapes::count(bool) { return Holder().hidden + 3; }

template <> int Box<char>::get() const;
template <> Box<char>::Box() { number = Holder().hidden + 4; }
template <> int Box<char>::get() const { return Holder().hidden + 5; }
template <> int Box<char>::set() { return Holder().hidden + 6; }
template <> int Box<char>::make() { return Holder().hidden + 7; }
template <> int Box<char>::Inner::go() { return Holder().hidden + 8; }
template <> struct Box<char>::Other {
  int go() { return Holder().hidden + 9; }
};

int main() {
  const short small = 0;
  if (shapes::count(1) != 5 || shapes::count(small) != 6 ||
      shapes::count(1L) != 2 || shapes::count('a') != 7 ||
      shapes::count(true) != 8)
    return 1;
  Box<char> box;
  if (box.number != 9 || box.get() != 10 || box.set() != 11 ||
      Box<char>::make() != 12 || Box<char>::Inner().go() != 13 ||
      Box<char>::Other().go() != 14)
    return 2;
  // The other instances keep the general members.
  Box<int> general;
  if (general.number != 10 || general.get() != 11 || general.set() != 12 ||
      Box<int>::make() != 13 || Box<int>::Inner().go() != 14 ||
      Box<int>::Other().go() != 15)
    return 3;
  return 0;
}
