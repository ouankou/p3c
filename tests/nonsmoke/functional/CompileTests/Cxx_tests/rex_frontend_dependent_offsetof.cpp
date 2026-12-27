// offsetof with a dependent type, member or array index.
#include <stddef.h>
struct inner {
  int x;
  int y[3];
};
struct plain {
  char c;
  inner in;
};
template <typename T> struct box {
  char c;
  T value;
  inner in;
};

template <typename T> struct position {
  static const size_t value = offsetof(T, in);
};
template <typename T> size_t field() { return offsetof(box<T>, value); }
template <typename T> size_t nested() { return offsetof(T, in.y[1]); }
template <typename T, int N> size_t element() { return offsetof(T, in.y[N]); }

int main() {
  bool same = position<plain>::value == offsetof(plain, in);
  same &= position<box<char> >::value == offsetof(box<char>, in);
  same &= field<short>() == offsetof(box<short>, value);
  same &= nested<plain>() == offsetof(plain, in.y[1]);
  same &= element<box<int>, 2>() == offsetof(box<int>, in.y[2]);
  return !same;
}
