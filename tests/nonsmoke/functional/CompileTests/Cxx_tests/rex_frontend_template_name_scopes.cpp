// Names of templates with arguments that are written in a class template: in
// sizeof, alignof, type traits, casts and new

template <class T> struct box {
  T value;
};
template <class T> using reference = T &;
template <class T> using pointer = T *;

namespace library {
template <class T> struct pair {
  T first, second;
};
template <class T> using twice = pair<T>;
inline namespace version {
template <class T> struct triple {
  T values[3];
};
} // namespace version
template <class T> struct sizes {
  static constexpr int own = sizeof(pair<T>);
  static constexpr int alias = sizeof(twice<T>);
  static constexpr int fixed = sizeof(pair<short>);
  static constexpr int fixed_alias = sizeof(twice<short>);
  static constexpr int in_inline = sizeof(triple<T>);
  static constexpr int global = sizeof(box<T>);
};

// A class is found by its name, its constructors are not
template <class T> struct counted {
  int *count;
  T value;
  counted(int *counter) : count(counter), value() {}
  counted(int *counter, T initial) : count(counter), value(initial) {}
  ~counted() { ++*count; }
  void destroy() { this->~counted(); }
  static int size(int n) { return n == 0 ? sizeof(counted) : alignof(counted); }
  counted *self() { return static_cast<counted *>(this); }
};
template <class T> struct counted<T *> {
  T *value;
  counted(T *initial) : value(initial) {}
  counted() : counted(nullptr) {}
  static int size() { return sizeof(counted); }
};
} // namespace library

template <int N> struct constant {
  static constexpr int value = N;
};
template <class T, class U> constexpr int same = 0;
template <class T> constexpr int same<T, T> = 1;

template <class T> struct holder : constant<sizeof(box<const T>)> {
  template <class U> struct inner {
    T outer;
    U own;
    static constexpr int size = sizeof(inner<U> *);
  };
  template <class U> using inner_alias = inner<U>;
  static constexpr int plain = sizeof(box<T>);
  static constexpr int constant_box = sizeof(box<const T>);
  static constexpr int fixed = sizeof(box<int>);
  static constexpr int alias = sizeof(reference<const T>);
  static constexpr int fixed_alias = sizeof(reference<int>);
  static constexpr int alias_pointer = sizeof(pointer<T>);
  static constexpr int elsewhere = sizeof(library::pair<T>);
  static constexpr int nested = sizeof(library::pair<box<pointer<T>>>);
  static constexpr int array = sizeof(box<T>[3]);
  static constexpr int address = sizeof(box<T> *);
  static constexpr int function = sizeof(box<T> (*)(reference<T>));
  static constexpr int alignment = alignof(box<T>);
  static constexpr int member = sizeof(inner<T>);
  static constexpr int member_alias = sizeof(inner_alias<char>);
  static constexpr bool constructible =
      __is_constructible(T, reference<const T>);
  static constexpr bool trait = __is_same(box<T>, box<pointer<T>>);
  static constexpr int cast = static_cast<int>(sizeof((box<T> *)nullptr));
  static constexpr int operand = sizeof(decltype(box<T>{}.value));
  static constexpr int types = same<box<T>, box<T>>;
  static_assert(sizeof(box<T>) == sizeof(T), "size");
  enum { enumerator = sizeof(box<T>) + sizeof(reference<int>) };
  int data[sizeof(library::pair<T>)];
  int initialized = sizeof(box<T>) + sizeof(reference<T>);
  template <class U = box<T>, int N = sizeof(box<U>)> static int defaults() {
    return N;
  }
  int body() const { return sizeof(box<T>) + sizeof(reference<int>); }
  int outside() const;
  auto trailing() const -> box<char[sizeof(box<T>)]> *;
  box<T> *create() const { return new box<T>{}; }
};
template <class T> int holder<T>::outside() const {
  return sizeof(inner<T>) + sizeof(box<T>) + sizeof(library::twice<T>);
}
template <class T>
auto holder<T>::trailing() const -> box<char[sizeof(box<T>)]> * {
  return nullptr;
}

template <template <class> class Outer, class T> struct applied {
  static constexpr int size = sizeof(Outer<T>);
  static constexpr int fixed = sizeof(Outer<char>);
  Outer<T> member;
  static Outer<char> shared;
  Outer<T> get();
  template <class U> static Outer<U> convert(U value) {
    Outer<U> result{value};
    return result;
  }
  friend T take(applied &from) {
    Outer<T> copy = from.member;
    return copy.value;
  }
};
template <template <class> class Outer, class T>
Outer<char> applied<Outer, T>::shared{4};
template <template <class> class Renamed, class T>
Renamed<T> applied<Renamed, T>::get() {
  Renamed<T> copy = member;
  return copy;
}
template <template <class> class Outer> using applied_alias = Outer<int>;
template <template <class> class Outer> int apply(Outer<int> argument) {
  Outer<int> copy = argument;
  return copy.value;
}

int main() {
  constexpr int integer = sizeof(int), any = sizeof(void *);
  typedef holder<int> h;
  h object{};
  auto *created = object.create();
  int result = created->value;
  delete created;
  typedef library::sizes<int> s;
  result += s::own - 2 * integer + s::alias - 2 * integer + s::fixed - 4 +
            s::fixed_alias - 4 + s::in_inline - 3 * integer + s::global -
            integer;
  result += h::value - integer + h::plain - integer + h::constant_box -
            integer + h::fixed - integer + h::alias - integer + h::fixed_alias -
            integer + h::alias_pointer - any + h::elsewhere - 2 * integer +
            h::nested - 2 * any + h::array - 3 * integer + h::address - any +
            h::function - any + h::alignment - integer + h::member -
            2 * integer + h::member_alias - 2 * integer + h::cast - any +
            h::operand - integer + h::types - 1 + h::enumerator - 2 * integer;
  result += h::inner<char>::size - any + !h::constructible + h::trait;
  result += int(sizeof(object.data)) - 2 * integer * integer +
            object.initialized - 2 * integer + h::defaults<>() - integer +
            object.body() - 2 * integer + object.outside() - 5 * integer +
            (object.trailing() != nullptr);
  result += applied<box, int>::size - integer + applied<box, int>::fixed - 1;
  applied<box, int> outer{{5}};
  result += outer.get().value + take(outer) - 10;
  result += outer.convert(6L).value - 6 + outer.shared.value - 4;
  result += applied_alias<box>{7}.value + apply(outer.member) - 12;
  int destroyed = 0;
  auto *slot = new library::counted<int>(&destroyed, 3);
  result += slot->self()->value - 3 + slot->size(1) - any;
  slot->destroy();
  result += destroyed - 1;
  ::operator delete(slot);
  result += library::counted<int *>::size() - any;
  return result;
}
