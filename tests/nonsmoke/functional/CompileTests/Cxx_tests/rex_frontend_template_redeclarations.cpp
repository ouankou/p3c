// Templates that are declared more than once: alias templates, and partial
// specializations that are declared before they are defined

template <class T> using member = typename T::type;
template <template <class> class Op, class T> struct apply {
  using type = Op<T>;
};
template <class T> using member = typename T::type;
template <class T> using applied = typename apply<member, T>::type;
struct with_type {
  using type = int;
};

// The type of a parameter names the alias template through another one
template <class...> using void_t = void;
template <class D, class, template <class...> class Op, class... Args>
struct detector {
  using type = D;
};
template <class D, template <class...> class Op, class... Args>
struct detector<D, void_t<Op<Args...>>, Op, Args...> {
  using type = Op<Args...>;
};
template <class T> using pointer_member = typename T::pointer;
template <class T> using pointer_member = typename T::pointer;
template <class T, class D>
using pointer_of = typename detector<T *, void, pointer_member, D>::type;
struct deleter {};
template <class T, class D = deleter> struct owner {
  using pointer = pointer_of<T, D>;
  pointer value;
  template <class U = D> explicit owner(pointer p) : value(p) {}
  pointer get() const { return value; }
};

namespace library {
template <class T> using address = T *;
}
namespace library {
template <class T> using address = T *;
template <class T> address<T> same(address<T> p) { return p; }
template <class T> struct holder {
  address<T> p;
};
} // namespace library

template <class T, class A> class vector;
template <class A> class vector<bool, A>;
template <class A> class vector<bool, A>;
template <class B> class vector<bool, B> {
  int *begin = nullptr;

public:
  int size() const;
  void clear() noexcept;
  template <class U> U get(U u) const;
  static int count;
  struct inner {
    int convert(B b);
  };
  ~vector() { clear(); }
};
template <class C> int vector<bool, C>::size() const {
  return begin ? 0 : sizeof(C);
}
template <class C> void vector<bool, C>::clear() noexcept { begin = nullptr; }
template <class C> template <class U> U vector<bool, C>::get(U u) const {
  return u;
}
template <class C> int vector<bool, C>::count = sizeof(C);
template <class C> int vector<bool, C>::inner::convert(C c) { return int(c); }

int main() {
  applied<with_type> x = 3;
  int i = 0;
  owner<int> object(&i);
  library::holder<int> holder{&i};
  int result = x - 3 + *object.get() + *library::same(&i) + *holder.p;
  vector<bool, char> v;
  result += v.size() - 1 + v.get(2) - 2 + vector<bool, char>::count - 1;
  return result + vector<bool, char>::inner().convert(1) - 1;
}
