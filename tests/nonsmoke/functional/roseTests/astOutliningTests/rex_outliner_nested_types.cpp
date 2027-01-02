// Each level of these types contains the one before.  Looking for local types
// and types without a name in all levels of each level takes twice as long for
// every level.
template <int N> struct rex_number {};
template <typename A, typename B> struct rex_pair {
  int value;
};

template <int N> struct rex_nested {
  typedef rex_pair<typename rex_nested<N - 1>::type, rex_number<N>> type;
};
template <> struct rex_nested<0> {
  typedef int type;
};

int main() {
  rex_nested<40>::type object = {2};
  int sum = 0;
#pragma rose_outline
  {
    rex_nested<30>::type other = {3};
    sum += object.value * other.value;
  }
  return sum == 6 ? 0 : 1;
}
