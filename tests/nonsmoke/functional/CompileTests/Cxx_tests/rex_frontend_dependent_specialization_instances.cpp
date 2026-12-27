// Partial specializations whose members use instances of the same template.
template <typename T, int N> struct span {
  T *data;
  span<const char, -1> bytes() const;
};
template <typename T> struct span<T, -1> {
  T *data;
  span<char, -1> *next;
  span<const char, -1> bytes() const { return {(const char *)data, nullptr}; }
  static int count(span<int, -1>) { return 1; }
};

template <typename T> struct list {
  T value;
  list<const T *> address() const { return {&value}; }
};
template <typename T> struct list<const T *> {
  const T *value;
  list<const T *> address() const { return *this; }
  list<T> copy() const { return {*value}; }
};

// Partial specializations that only the elements of a binding need.
namespace library {
template <typename K, typename V> struct entry {
  K key;
  V value;
};
template <typename V> struct table {
  typedef entry<const int, V> type;
  type entries[2];
  const type *begin() const { return entries; }
  const type *end() const { return entries + 2; }
};
struct text {
  int length;
};
} // namespace library
namespace std {
typedef decltype(sizeof(0)) size_t;
template <typename T> struct tuple_size;
template <typename T> struct tuple_size<const T> : tuple_size<T> {};
template <size_t I, typename T> struct tuple_element;
template <size_t I, typename T> struct tuple_element<I, const T> {
  typedef const typename tuple_element<I, T>::type type;
};
template <typename K, typename V> struct tuple_size<library::entry<K, V>> {
  static constexpr size_t value = 2;
};
template <typename K, typename V>
struct tuple_element<0, library::entry<K, V>> {
  typedef K type;
};
template <typename K, typename V>
struct tuple_element<1, library::entry<K, V>> {
  typedef V type;
};
} // namespace std
namespace library {
template <std::size_t I, typename K, typename V>
const typename std::tuple_element<I, entry<K, V>>::type &
get(const entry<K, V> &e) {
  if constexpr (I == 0)
    return e.key;
  else
    return e.value;
}
} // namespace library
int sum(const library::table<library::text> &values) {
  int result = 0;
  for (const auto &[number, text] : values)
    result += number + text.length;
  return result;
}
int first(const library::entry<int, library::text> &values) {
  if (auto &[number, text] = values; text.length == 3)
    return number;
  return 0;
}

int main() {
  int number = 0;
  span<const int, -1> part{&number, nullptr};
  int spans = part.bytes().data[0] + part.count({});

  int lists = list<int>{4}.address().address().copy().value;
  int bindings = sum({{{1, {1}}, {2, {2}}}}) + first({7, {3}});
  return spans + lists + bindings - (1 + 4 + 6 + 7);
}
