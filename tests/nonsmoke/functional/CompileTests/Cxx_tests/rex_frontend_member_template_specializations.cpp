// Member templates that are specialized for one instance of their class.  Clang
// keeps the specialization as a redeclaration of the template in the instance,
// whose other members are not written in the source.

template <class T> struct Outer {
  template <class U> struct Inner {
    int value = 1;
    int member() { return 2; }
    static int shared;
    struct Deep;
  };
  template <class U> static int variable;
  template <class U> int function(U) { return 3; }
  template <class U> static int fixed(U) { return 4; }
};
template <class T> template <class U> int Outer<T>::variable = 5;
template <class T> template <class U> int Outer<T>::variable<U *> = 6;
template <class T> template <class U> int Outer<T>::Inner<U>::shared = 7;

// A class, its members and its own specializations.
template <> template <class U> struct Outer<int>::Inner;
template <> template <class U> struct Outer<int>::Inner {
  int value = 10;
  int member();
  template <class V> int convert(V);
  static int shared;
  struct Deep;
};
template <> template <class U> int Outer<int>::Inner<U>::member() { return 11; }
template <>
template <class U>
template <class V>
int Outer<int>::Inner<U>::convert(V value) {
  return value + 12;
}
template <> template <class U> int Outer<int>::Inner<U>::shared = 13;
template <> template <class U> struct Outer<int>::Inner<U>::Deep {
  int value = 14;
};
template <> template <class U> struct Outer<int>::Inner<U *> {
  int value = 15;
};
template <> template <> struct Outer<int>::Inner<bool> {
  int value = 16;
};

// Functions, one of them declared first.
template <> template <class U> int Outer<int>::function(U);
template <> template <class U> int Outer<int>::function(U value) {
  return value + 20;
}
template <> template <class U> int Outer<int>::fixed(U value) {
  return value + 21;
}
template <> template <> int Outer<int>::fixed(char) { return 22; }

// Variables.
template <> template <class U> int Outer<int>::variable = 30;
template <> template <class U> int Outer<int>::variable<U &> = 31;
template <> template <> int Outer<int>::variable<bool> = 32;

// The class is in a namespace, and one specialization is outside of it.
namespace space {
template <class T> struct Outer {
  template <class U> struct Inner {
    int value = 1;
  };
  template <class U> int function(U) { return 2; }
};
template <> template <class U> struct Outer<char>::Inner {
  int value = 40;
};
} // namespace space
template <> template <class U> struct space::Outer<int>::Inner {
  int value = 41;
};
template <> template <class U> int space::Outer<int>::function(U) { return 42; }

// Used by a template that is instantiated later.
template <class T> struct User {
  typename Outer<T>::template Inner<T> inner;
  int read() { return inner.value; }
};

int main() {
  Outer<int>::Inner<char> inner;
  if (inner.value != 10 || inner.member() != 11 || inner.convert(1) != 13 ||
      Outer<int>::Inner<char>::shared != 13 ||
      Outer<int>::Inner<char>::Deep().value != 14)
    return 1;
  if (Outer<int>::Inner<char *>().value != 15 ||
      Outer<int>::Inner<bool>().value != 16)
    return 2;
  if (Outer<int>().function(1) != 21 || Outer<int>::fixed(1) != 22 ||
      Outer<int>::fixed('a') != 22)
    return 3;
  if (Outer<int>::variable<char> != 30 || Outer<int>::variable<char &> != 31 ||
      Outer<int>::variable<bool> != 32)
    return 4;
  if (space::Outer<char>::Inner<int>().value != 40 ||
      space::Outer<int>::Inner<int>().value != 41 ||
      space::Outer<int>().function(1) != 42)
    return 5;

  // The other instances keep the general templates.
  Outer<char>::Inner<int> general;
  if (general.value != 1 || general.member() != 2 ||
      Outer<char>::Inner<int>::shared != 7 || Outer<char>().function(1) != 3 ||
      Outer<char>::fixed(1) != 4 || Outer<char>::variable<int> != 5 ||
      Outer<char>::variable<int *> != 6 ||
      space::Outer<long>::Inner<int>().value != 1 ||
      space::Outer<long>().function(1) != 2)
    return 6;
  if (User<int>().read() != 10 || User<char>().read() != 1)
    return 7;
  return 0;
}
