// Vector types with a size or an element type that depends on the parameters
// of a template

typedef int fixed __attribute__((vector_size(16)));

template <int N> struct sized {
  typedef int type __attribute__((vector_size(N)));
  typedef int extended __attribute__((ext_vector_type(N / 4)));
};
template <class T> struct elements {
  typedef T type __attribute__((vector_size(4 * sizeof(T))));
  typedef T bytes __attribute__((vector_size(32)));
  static constexpr int count = sizeof(type) / sizeof(T);
};
template <class T, int N> struct both {
  using type = T __attribute__((vector_size(N * sizeof(T))));
  type value;
  T sum() const {
    T result = 0;
    for (int i = 0; i < N; i++)
      result += value[i];
    return result;
  }
};

template <class T, int N> using vector = T __attribute__((ext_vector_type(N)));
template <class T, int N> T last(vector<T, N> v) { return v[N - 1]; }
template <class T, int N>
auto add(vector<T, N> a, vector<T, N> b) -> vector<T, N> {
  vector<T, N> result = a + b;
  return result;
}

// Distinguished by the size and by the element type
template <class T> struct kind {
  static constexpr int value = 0;
};
template <int N> struct kind<vector<int, N>> {
  static constexpr int value = N;
};
template <int N> struct kind<vector<short, N>> {
  static constexpr int value = 100 + N;
};

sized<16>::type global = {1, 2, 3, 4};

int main() {
  fixed other = global;
  sized<16>::extended extended = {5, 6, 7, 8};
  elements<short>::type four = {1, 2, 3, 4};
  elements<double>::bytes doubles = {1.5, 2.5, 3.5, 4.5};
  both<long, 2> pair = {{3, 4}};
  vector<int, 2> two = {1, 2};
  int result = other[3] - 4 + extended[1] - 6 + four[2] - 3;
  result += doubles[3] != 4.5;
  result += elements<short>::count - 4 + int(pair.sum()) - 7;
  result += last<int, 2>(two) - 2 + add<int, 2>(two, two)[0] - 2;
  result += kind<vector<int, 4>>::value - 4 + kind<vector<short, 8>>::value -
            108 + kind<int>::value;
  return result;
}
