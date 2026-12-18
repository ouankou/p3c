// A dependent T{...} keeps one pair of braces: the braces delimit the
// construction and the list elements are its arguments.
template <int N> struct Sequence {};
template <class T> struct Box {
  T value;
};

template <class T> int sequence_size(Sequence<sizeof(T)>) { return sizeof(T); }

template <class T> int dependent_braced_construction(T value) {
  Sequence<sizeof(T)> empty = Sequence<sizeof(T)>{};
  Box<T> one = Box<T>{value};
  Box<Box<T>> nested = Box<Box<T>>{Box<T>{value}};
  return sequence_size<T>(Sequence<sizeof(T)>{}) + sequence_size<T>(empty) +
         static_cast<int>(one.value + nested.value.value);
}

int dependent_braced_construction_use() {
  return dependent_braced_construction(1);
}
