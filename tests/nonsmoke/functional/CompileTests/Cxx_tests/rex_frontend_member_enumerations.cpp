// Enumerations of class templates that are defined outside of their class. The
// headers in front of them can have other names for the parameters.
template <class T> struct plain {
  enum kind : int;
  int size() const;
};
template <class U> enum plain<U>::kind : int { bytes = sizeof(U), none = 0 };
template <class V> int plain<V>::size() const { return bytes; }

// The type of the constants depends on the parameter.
template <class T> struct scoped {
  enum class kind : T;
  T last() const;
};
template <typename U> enum class scoped<U>::kind : U { first = 7, last = U(9) };
template <class T> T scoped<T>::last() const {
  return static_cast<T>(kind::last);
}

// For one instance
template <class T> struct single {
  enum kind : int;
  static const int count = 1;
};
template <> enum single<int>::kind : int { one = single<int>::count };
template <class T> enum single<T>::kind : int { one = 10 };

// Two levels
template <class T> struct outer {
  template <class U, int N> struct inner {
    enum kind : unsigned;
  };
  struct member {
    enum kind : long;
  };
};
template <class X>
template <class Y, int M>
enum outer<X>::inner<Y, M>::kind : unsigned {
  sum = sizeof(X) + sizeof(Y) + M
};
template <> enum outer<char>::member::kind : long { value = 40 };
template <class X> enum outer<X>::member::kind : long { value = sizeof(X) * 2 };

namespace space {
template <class T, T Value> struct constant {
  enum kind : T;
};
} // namespace space
template <class A, A B> enum space::constant<A, B>::kind : A { result = B };

// Without a template
struct ordinary {
  enum kind : short;
};
enum ordinary::kind : short { three = 3 };

int main() {
  if (plain<char>::bytes != 1 || plain<int>().size() != sizeof(int))
    return 1;
  if (scoped<long>().last() != 9 ||
      scoped<char>::kind::first != scoped<char>::kind(7))
    return 2;
  if (single<int>::one != 1 || single<char>::one != 10)
    return 3;
  if (outer<char>::inner<char, 5>::sum != 7 ||
      outer<short>::member::value != 4 || outer<char>::member::value != 40)
    return 4;
  if (space::constant<int, 6>::result != 6 || ordinary::three != 3)
    return 5;
  return 0;
}
