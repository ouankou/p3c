// Specializations of member templates that are declared outside of the class
// before they are defined, or that are only declared
struct outer {
  template <typename R> struct later;
  template <typename R> struct here {
    static const int n = 1;
  };
};
template <typename R> struct outer::later {
  static const int n = 4;
};
template <typename R> struct outer::later<R &>;
template <> struct outer::later<char>;
template <typename R> struct outer::later<R &> {
  static const int n = 5;
};
template <> struct outer::later<char> {
  static const int n = 6;
};
template <typename R> struct outer::here<R *>;
template <> struct outer::here<char>;
template <> struct outer::here<int>;
template <> struct outer::here<int> {
  static const int n = 2;
};

template <typename A> struct generic {
  template <typename R> struct inner {
    static const int n = 1;
  };
};
template <typename A> template <typename R> struct generic<A>::inner<R &>;
template <> template <typename R> struct generic<char>::inner<R *>;
template <> template <> struct generic<int>::inner<int>;
template <typename B> template <typename S> struct generic<B>::inner<S &> {
  static const int n = 2;
};
template <> template <typename R> struct generic<char>::inner<R *> {
  static const int n = 3;
};
template <> template <> struct generic<int>::inner<int> {
  static const int n = 4;
};

int main() {
  if (outer::later<int>::n != 4 || outer::later<int &>::n != 5 ||
      outer::later<char>::n != 6)
    return 1;
  if (outer::here<long>::n != 1 || outer::here<int>::n != 2)
    return 2;
  if (generic<int>::inner<long>::n != 1 ||
      generic<int>::inner<long &>::n != 2 ||
      generic<char>::inner<int *>::n != 3 || generic<int>::inner<int>::n != 4)
    return 3;
  return 0;
}
