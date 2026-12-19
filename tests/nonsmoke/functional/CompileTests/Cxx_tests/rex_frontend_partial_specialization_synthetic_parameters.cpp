// A partial specialization defined without a prior declaration gets a
// synthetic first declaration.  That declaration writes no template header,
// so its parameters carry no source position; the definition's header does.
typedef __SIZE_TYPE__ size_t;

template <typename T> struct extent;

template <typename T, size_t N> struct extent<T[N]> {
  static const size_t value = N;
  template <typename U> struct rebind {
    typedef extent<U[N]> other;
  };
};

// A partial specialization declared before its definition.
template <typename T> struct rank;
template <typename T, size_t N> struct rank<T[N]>;
template <typename T, size_t N> struct rank<T[N]> {
  static const size_t value = 1 + N - N;
};

template <typename T, T V> struct constant;
template <int V> struct constant<int, V> {
  static const int value = V;
};

typedef extent<int[4]>::rebind<long>::other rebound;

int main() {
  return static_cast<int>(rebound::value + rank<char[3]>::value) +
         constant<int, 2>::value - 7;
}
