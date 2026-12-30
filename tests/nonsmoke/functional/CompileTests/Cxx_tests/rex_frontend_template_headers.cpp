// The headers that the source writes in front of members outside of their
// class.  A specialization needs one `template <>` for every class or template
// that it names an instance of, and none for the others.
template <class T> struct box {
  static T plain;
  template <class U> static U scaled;
  int get() const { return 1; }
  template <class U> int add(U) { return 2; }
  template <class U> struct part {
    int k = 3;
    template <class V> int both(V) { return 4; }
    template <class V> struct inner {
      int k = 5;
      int size() const;
    };
  };
  struct piece {
    int k = 6;
  };
};
template <class T> T box<T>::plain = T(7);
template <class T> template <class U> U box<T>::scaled = U(8);
template <class T>
template <class U>
template <class V>
int box<T>::part<U>::inner<V>::size() const {
  return sizeof(T) + sizeof(U) + sizeof(V);
}

// Partial specializations
template <class T> template <class U> struct box<T>::part<U *> {
  int k = 33;
  int size() const;
};
template <class T> template <class U> int box<T>::part<U *>::size() const {
  return sizeof(T) + sizeof(U);
}
template <class T>
template <class U>
template <class V>
struct box<T>::part<U>::inner<V *> {
  int k = 34;
};
template <> template <class U> struct box<short>::part<U &> {
  int k = 35;
};

// Every level is specialized.
template <> int box<int>::plain = 20;
template <> int box<int>::get() const { return 21; }
template <> template <> int box<int>::add(char) { return 22; }
template <> template <> int box<int>::add<long>(long) { return 23; }
template <> template <> int box<int>::scaled<int> = 24;
template <>
template <>
char box<int>::scaled<char> = 25;
template <> struct box<int>::piece {
  int k = 26;
};
template <> template <> struct box<int>::part<int> {
  int k = 27;
  template <class V> int both(V) { return 28; }
  int own();
};
int box<int>::part<int>::own() { return 29; }
template <> int box<int>::part<int>::both(char) { return 30; }
template <> template <> template <> int box<char>::part<char>::both(int) {
  return 31;
}
template <> template <> template <> struct box<char>::part<char>::inner<char> {
  int k = 32;
};

// The members of a specialized class have no header for it.
template <> struct box<bool> {
  int get() const;
  template <class U> int add(U);
  template <class U> static U scaled;
  template <class U> struct part;
  struct piece;
};
int box<bool>::get() const { return 40; }
template <class U> int box<bool>::add(U) { return 41; }
template <> int box<bool>::add(int) { return 42; }
template <class U> U box<bool>::scaled = U(43);
template <> int box<bool>::scaled<int> = 44;
template <class U> struct box<bool>::part {
  int k = 45;
};
template <> struct box<bool>::part<int> {
  int k = 46;
};
struct box<bool>::piece {
  int k = 47;
};

// Functions and variables of namespaces, and classes without parameters
namespace shapes {
template <class T> int count(T) { return 50; }
template <class T> T limit = T(51);
template <class T> struct area {
  int k = 52;
};
} // namespace shapes
template <> int shapes::count(int) { return 53; }
template <> int shapes::limit<int> = 54;
template <> struct shapes::area<int> {
  int k = 55;
};
struct user {
  template <class T> int count(T) { return 56; }
};
template <> int user::count(char) { return 57; }
extern "C++" template <> int shapes::count(long) { return 58; }

// A declaration, a friend, and the definition
template <> int shapes::count<short>(short);
struct holder {
  friend int box<long>::get() const;
};
template <> inline int shapes::count<short>(short) { return 59; }

// Macros
#define SPECIALIZE template <>
#define MEMBER(type, value)                                                    \
  template <> int box<type>::get() const { return value; }
SPECIALIZE SPECIALIZE int box<short>::add(int) { return 60; }
MEMBER(short, 61)

int main() {
  if (box<int>::plain != 20 || box<int>().get() != 21 ||
      box<int>().add('a') != 22 || box<int>().add(1L) != 23 ||
      box<int>().add(1) != 2 || box<char>::plain != 7)
    return 1;
  if (box<int>::scaled<int> != 24 || box<int>::scaled<char> != 25 ||
      box<int>::scaled<long> != 8 || box<int>::piece().k != 26 ||
      box<char>::piece().k != 6)
    return 2;
  box<int>::part<int> part;
  box<char>::part<char> other;
  if (part.k != 27 || part.both(1) != 28 || part.own() != 29 ||
      part.both('a') != 30 || other.both(1) != 31 || other.both('a') != 4 ||
      box<char>::part<char>::inner<char>().k != 32)
    return 3;
  if (box<double>::part<char *>().k != 33 ||
      box<double>::part<char *>().size() != 9 ||
      box<double>::part<char>::inner<char *>().k != 34 ||
      box<double>::part<char>::inner<bool>().size() != 10 ||
      box<short>::part<int &>().k != 35 || box<short>::part<int>().k != 3)
    return 4;
  if (box<bool>().get() != 40 || box<bool>().add('a') != 41 ||
      box<bool>().add(1) != 42 || box<bool>::scaled<char> != 43 ||
      box<bool>::scaled<int> != 44 || box<bool>::part<char>().k != 45 ||
      box<bool>::part<int>().k != 46 || box<bool>::piece().k != 47)
    return 5;
  if (shapes::count('a') != 50 || shapes::limit<char> != 51 ||
      shapes::area<char>().k != 52 || shapes::count(1) != 53 ||
      shapes::limit<int> != 54 || shapes::area<int>().k != 55 ||
      user().count(1) != 56 || user().count('a') != 57 ||
      shapes::count(1L) != 58 || shapes::count<short>(1) != 59)
    return 6;
  if (box<short>().add(1) != 60 || box<short>().get() != 61)
    return 7;
  return 0;
}
