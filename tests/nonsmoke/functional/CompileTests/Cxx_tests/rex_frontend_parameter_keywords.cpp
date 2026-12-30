// A class template and the definitions of its members can declare the same
// parameter once with class and once with typename.
template <class T> struct data {
  static int count;
  static const int sizes[];
  template <class U> static int many;
};
template <typename T> int data<T>::count = 1;
template <typename U> const int data<U>::sizes[] = {sizeof(U), 2};
template <typename T> template <typename V> int data<T>::many = sizeof(V);

template <typename T> struct members {
  struct part;
  template <typename U> struct pair;
  T same(T value);
  template <typename U> U second(T, U value);
};
template <class U> struct members<U>::part {
  U value;
  U get() const { return value; }
};
template <class X> template <class Y> struct members<X>::pair {
  X first;
  Y second;
};
template <class U> U members<U>::same(U value) {
  U copy = value;
  return copy;
}
template <class X> template <class Y> Y members<X>::second(X, Y value) {
  return value;
}

// Also in partial specializations and in later declarations
template <class T, class U> struct special;
template <typename T, class U> struct special {
  static U value;
};
template <typename T> struct special<T, int> {
  static int value;
  int get() const;
};
template <class T, typename U> U special<T, U>::value = U(3);
template <class T> int special<T, int>::value = 4;
template <class T> int special<T, int>::get() const {
  T one = T(1);
  return value + one;
}

template <template <class> class C, class T> struct holder {
  static int count;
  static C<T> object;
};
template <template <typename> class C, typename T> int holder<C, T>::count = 5;
template <template <class> class C, typename T> C<T> holder<C, T>::object = {};

int main() {
  if (data<char>::count != 1 || data<char>::sizes[0] != 1 ||
      data<char>::many<short> != sizeof(short))
    return 1;
  members<int>::part part = {7};
  members<int>::pair<char> pair = {8, 9};
  if (part.get() != 7 || pair.first + pair.second != 17 ||
      members<int>().same(6) != 6 || members<char>().second('a', 5) != 5)
    return 2;
  if (special<char, long>::value != 3 || special<char, int>().get() != 5)
    return 3;
  if (holder<members, int>::count != 5)
    return 4;
  return 0;
}
