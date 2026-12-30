// Members of constrained class templates that are defined outside of them.  Each
// header has to repeat the constraints of its class.
template <class T> concept word = sizeof(T) == 4;
namespace shapes {
template <class T, class U> concept same_size = sizeof(T) == sizeof(U);
}

template <word T> struct box {
  int n;
  static int total;
  template <word U> static int scaled;
  box();
  template <word U> explicit box(U);
  ~box();
  box &operator=(int);
  operator int() const;
  int get(word auto) const;
  template <shapes::same_size<T> U> int add(U) const;
  struct piece;
  template <word U> struct part {
    int k = 1;
  };
};
template <word T> int box<T>::total = 2;
template <word T> template <word U> int box<T>::scaled = 3;
template <word T> box<T>::box() : n(4) {}
template <word T> template <word U> box<T>::box(U u) : n(u) {}
template <word T> box<T>::~box() { ++total; }
template <word T> box<T> &box<T>::operator=(int x) {
  n = x;
  return *this;
}
template <word T> box<T>::operator int() const { return n; }
template <word T> int box<T>::get(word auto x) const { return n + x; }
template <word T>
template <shapes::same_size<T> U>
int box<T>::add(U u) const {
  return n - u;
}
template <word T> struct box<T>::piece {
  T k = 5;
};
template <word T> template <word U> struct box<T>::part<U &> {
  int k = 6;
};

template <class T>
  requires word<T>
struct slot {
  int f() const;
  static int total;
  struct piece;
  template <class U>
    requires shapes::same_size<T, U>
  struct part;
  template <class U>
    requires word<U>
  int g(U) const;
  template <class U>
    requires(!word<U>)
  int g(U) const;
  template <class U> struct open {
    int k = 1;
  };
};
template <class X>
  requires word<X>
int slot<X>::f() const {
  return sizeof(X);
}
template <class X>
  requires word<X>
int slot<X>::total = 5;
template <class X>
  requires word<X>
struct slot<X>::piece {
  X k = 6;
};
template <class X>
  requires word<X>
template <class Y>
  requires shapes::same_size<X, Y>
struct slot<X>::part {
  X x = 7;
  Y y = 8;
};
template <class X>
  requires word<X>
template <class Y>
  requires word<Y>
int slot<X>::g(Y y) const {
  return y;
}
template <class X>
  requires word<X>
template <class Y>
  requires(!word<Y>)
int slot<X>::g(Y) const {
  return 9;
}
template <class X>
  requires word<X>
template <class Y>
struct slot<X>::open<Y *> {
  int k = 10;
};
template <> int slot<unsigned>::f() const { return 11; }

// Values, packs, templates and requires-expressions
template <int N>
  requires(N > 3)
struct grid {
  int f() const;
  template <int M>
    requires(M > N)
  struct part;
};
template <int K>
  requires(K > 3)
int grid<K>::f() const {
  return K;
}
template <int K>
  requires(K > 3)
template <int M>
  requires(M > K)
struct grid<K>::part {
  int k = K * M;
};
template <class... T>
  requires(sizeof...(T) > 1)
struct list {
  int f() const;
};
template <class... T>
  requires(sizeof...(T) > 1)
int list<T...>::f() const {
  return sizeof...(T);
}
template <class T> struct empty {};
template <template <class> class A>
  requires(sizeof(A<int>) == 1)
struct user {
  int f() const;
};
template <template <class> class A>
  requires(sizeof(A<int>) == 1)
int user<A>::f() const {
  return 12;
}
template <class T>
  requires requires(T a) { a + 1; }
struct sum {
  int f() const;
};
template <class T>
  requires requires(T a) { a + 1; }
int sum<T>::f() const {
  return 13;
}
template <class T, class U> struct pair {};
template <class T, class U>
  requires word<T>
struct pair<T, U *> {
  int f() const;
};
template <class T, class U>
  requires word<T>
int pair<T, U *>::f() const {
  return 14;
}

int main() {
  {
    box<int> b, c(7);
    if (b != 4 || c != 7 || b.get(1) != 5 || c.add(2u) != 5)
      return 1;
    b = 9;
    if (b != 9 || box<int>::total != 2 || box<int>::scaled<int> != 3)
      return 2;
  }
  if (box<int>::total != 4 || box<int>::piece().k != 5 ||
      box<int>::part<int &>().k != 6 || box<int>::part<int>().k != 1)
    return 3;
  slot<int> s;
  if (s.f() != 4 || slot<int>::total != 5 || slot<int>::piece().k != 6 ||
      slot<int>::part<unsigned>().y != 8 || s.g(8) != 8 || s.g('a') != 9 ||
      slot<int>::open<int *>().k != 10 || slot<unsigned>().f() != 11)
    return 4;
  if (grid<4>().f() != 4 || grid<4>::part<5>().k != 20 ||
      list<int, char>().f() != 2 || user<empty>().f() != 12 ||
      sum<int>().f() != 13 || pair<int, char *>().f() != 14)
    return 5;
  return 0;
}
