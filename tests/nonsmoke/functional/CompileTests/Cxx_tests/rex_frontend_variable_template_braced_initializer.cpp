// A variable template, its specializations and an array of either can have a
// braced initializer.  The list keeps the one source range that it was
// translated with.
struct rex_pair {
  int first;
  int second;
};

template <class T> int rex_array[2] = {1, 2};
template <> int rex_array<int>[3] = {3, 4, 5};
template <class T> int rex_array<T *>[1] = {6};

template <class T> rex_pair rex_aggregate = {1, 2};
template <> rex_pair rex_aggregate<int> = {3, 4};
template <class T> rex_pair rex_aggregate<T *> = {5, 6};

template <class T> int rex_direct{7};
template <> int rex_direct<int>{8};
template <class T> int rex_direct<T *>{9};

template <class T> rex_pair rex_nested[2] = {{1, 2}, {3, 4}};

int main() {
  int sum = rex_array<char>[1] + rex_array<int>[2] + rex_array<char *>[0];
  sum += rex_aggregate<char>.second + rex_aggregate<int>.second +
         rex_aggregate<char *>.second;
  sum += rex_direct<char> + rex_direct<int> + rex_direct<char *>;
  sum += rex_nested<char>[1].second;
  return sum == 2 + 5 + 6 + 2 + 4 + 6 + 7 + 8 + 9 + 4 ? 0 : 1;
}
