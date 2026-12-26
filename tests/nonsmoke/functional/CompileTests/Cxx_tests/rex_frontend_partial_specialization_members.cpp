// Members of partial specializations that are defined outside of their class.
struct first {};
template <typename K, typename V> struct pair {
  K key;
  V value;
};

template <typename K, typename V, typename Select, bool Unique = true>
struct base {};
template <typename K, typename V>
struct base<K, pair<const K, V>, first, true> {
  using key_type = K;
  using mapped_type = V;
  mapped_type values[2];
  mapped_type &operator[](const key_type &key);
  mapped_type &operator[](key_type &&key);
  static int count();
};
template <typename K, typename V>
auto base<K, pair<const K, V>, first, true>::operator[](const key_type &key)
    -> mapped_type & {
  return values[key];
}
template <typename Key, typename Value>
auto base<Key, pair<const Key, Value>, first, true>::operator[](key_type &&key)
    -> mapped_type & {
  return values[key];
}
template <typename K, typename V>
int base<K, pair<const K, V>, first, true>::count() {
  return 2;
}

template <typename K, typename V>
struct table : base<K, pair<const K, V>, first> {};

template <typename K, typename V> struct map {
  table<K, V> entries;
  V &operator[](const K &key) { return entries[key]; }
  V &operator[](K &&key) { return entries[static_cast<K &&>(key)]; }
  int size() const { return entries.count(); }
};

int main() {
  map<int, long> m;
  int key = 1;
  m[0] = 3;
  m[key] = 4;
  return m[key] - m[0] + m.size() - 3;
}
