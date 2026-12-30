// Classes in an instance of a class template that the source specializes.  They
// can be declared first, also without a definition.

template <class T> struct Outer {
  struct Plain {
    int value = 1;
  };
  template <class U> struct Inner {
    int value = 2;
  };
  template <class U> struct Inner<U *> {
    int value = 3;
  };
};
template <> struct Outer<int>::Plain;
template <> template <> struct Outer<int>::Inner<char>;
template <> template <> struct Outer<int>::Inner<bool>;
template <> template <class U> struct Outer<char>::Inner;

// The declarations are needed here.
int read(const Outer<int>::Plain &, const Outer<int>::Inner<char> &);
int read(const Outer<int>::Inner<bool> *pointer) { return pointer == nullptr; }
template <class U> int read(const Outer<char>::Inner<U> &);

template <> struct Outer<int>::Plain {
  int other = 4;
  struct Deep;
};
struct Outer<int>::Plain::Deep {
  int value = 5;
};
template <> template <> struct Outer<int>::Inner<char> {
  int other = 6;
};
template <> template <class U> struct Outer<char>::Inner {
  int other = 7;
};

int read(const Outer<int>::Plain &plain, const Outer<int>::Inner<char> &inner) {
  return plain.other * 10 + inner.other;
}
template <class U> int read(const Outer<char>::Inner<U> &inner) {
  return inner.other;
}

namespace space {
template <class T> struct Outer {
  struct Plain {
    int value = 1;
  };
  template <class U> struct Inner {
    int value = 2;
  };
};
template <> struct Outer<int>::Plain;
} // namespace space
template <> template <> struct space::Outer<int>::Inner<char>;
namespace space {
template <> struct Outer<int>::Plain {
  int value = 8;
};
template <> template <> struct Outer<int>::Inner<char> {
  int value = 9;
};
} // namespace space

int main() {
  if (read(Outer<int>::Plain(), Outer<int>::Inner<char>()) != 46 ||
      read(static_cast<Outer<int>::Inner<bool> *>(nullptr)) != 1 ||
      read(Outer<char>::Inner<int>()) != 7 ||
      Outer<int>::Plain::Deep().value != 5)
    return 1;
  if (space::Outer<int>::Plain().value != 8 ||
      space::Outer<int>::Inner<char>().value != 9)
    return 2;
  // The other instances keep the general classes.
  if (Outer<long>::Plain().value != 1 ||
      Outer<long>::Inner<char>().value != 2 ||
      Outer<int>::Inner<char *>().value != 3 ||
      space::Outer<long>::Plain().value != 1 ||
      space::Outer<long>::Inner<char>().value != 2)
    return 3;
  return 0;
}
