// Functions with template template parameters that are declared several times.
// Each declaration has its own parameters.
template <class T> struct Value {
  T item;
  Value(T value) : item(value) {}
};
template <class T, int size> struct Row {
  T items[size];
};
template <class... Types> struct List {};

template <template <class> class Box> int fixed(const Box<int> &);
template <template <class> class Any> int fixed(const Any<int> &box) {
  return box.item;
}

template <template <class, int> class Rows, class T, int size>
T sum(Rows<T, size> *);
template <template <class, int> class Many, class Number, int count>
Number sum(Many<Number, count> *row) {
  Number total = 0;
  for (int i = 0; i < count; ++i)
    total += row->items[i];
  return total;
}

// The order of the parameters makes another function.
template <template <class> class First, template <class> class Second>
int choose(First<int>, Second<int>);
template <template <class> class First, template <class> class Second>
int choose(Second<int>, First<int>, int);
template <template <class> class One, template <class> class Two>
int choose(One<int> one, Two<int> two) {
  return one.item - two.item;
}
template <template <class> class One, template <class> class Two>
int choose(Two<int> two, One<int> one, int factor) {
  return (two.item + one.item) * factor;
}

template <template <class...> class Pack, class... Types>
int length(Pack<Types...>);
template <template <class...> class Some, class... Each>
int length(Some<Each...>) {
  return sizeof...(Each);
}

template <class T> struct Reader {
  template <template <class> class Box> T read(const Box<T> *);
  template <template <class> class Box> struct Inner {
    static T twice(Box<T>);
    static Box<T> stored;
  };
};
template <class U>
template <template <class> class Any>
U Reader<U>::read(const Any<U> *box) {
  return box->item;
}
template <class U>
template <template <class> class Any>
U Reader<U>::Inner<Any>::twice(Any<U> box) {
  return box.item * 2;
}
template <class U>
template <template <class> class Any>
Any<U> Reader<U>::Inner<Any>::stored = Any<U>(5);

// An empty argument list makes a type of the parameter, too.
template <class T = int> struct Single {
  T item = 3;
  T get() const { return item; }
};
template <template <class...> class Box> struct Holder {
  Box<> value;
  Box<> *pointer = &value;
  int first(Box<> box, const Box<> &other);
  Box<> second() { return Box<>(); }
  int member() {
    int Box<>::*item = &Box<>::item;
    return value.*item;
  }
};
template <template <class...> class Any>
int Holder<Any>::first(Any<> box, const Any<> &other) {
  return box.item + other.get();
}
template <template <class...> class Box> int empty(const Box<> &);
template <template <class...> class Any> int empty(const Any<> &box) {
  return box.item;
}
template <template <class...> class Box> struct Derived : Box<> {
  Derived() : Box<>() {}
  int read() { return Box<>::get(); }
};

int main() {
  const Value<int> seven(7);
  Row<int, 3> row = {{1, 2, 3}};
  int failures = fixed(seven) != 7;
  failures += sum(&row) != 6;
  failures += choose(seven, Value<int>(4)) != 3;
  failures += choose(seven, Value<int>(4), 2) != 22;
  failures += length(List<int, long, char>()) != 3;
  failures += Reader<int>().read(&seven) != 7;
  failures += Reader<int>::Inner<Value>::twice(seven) != 14;
  failures += Reader<int>::Inner<Value>::stored.item != 5;
  Holder<Single> holder;
  failures += holder.first(Single<>(), holder.value) != 6;
  failures += holder.second().item != 3;
  failures += holder.member() + holder.pointer->item != 6;
  failures += empty<Single>(holder.value) != 3;
  failures += Derived<Single>().read() != 3;
  return failures;
}
