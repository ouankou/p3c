// Dependent types that are written through aliases, while Clang's canonical
// types name the members themselves or another template's parameters.
template <typename A> struct traits {
  typedef A *pointer;
  typedef A value;
  template <typename B> struct rebind {
    typedef B *other;
  };
  static A make() { return 3; }
};

// Members that are used ahead of their declaration.
template <typename V, typename N> class common {
  using Traits = traits<N>;
  typedef traits<V> Values;

public:
  common() : field(), values(), count(0) {}
  bool empty() const noexcept { return field == nullptr; }
  void set(N *p) { field = p; }
  N read() const { return *field + get(0) + *shared + cell.item + *rebound; }
  bool other() {
    inner i;
    i.link = &count;
    return *i.link == count;
  }

private:
  typename Traits::pointer field;
  typename Values::pointer const values;
  typename Traits::value count;
  static typename Traits::pointer shared;
  typename Traits::value get(typename Traits::value offset) const {
    return offset + later();
  }
  typename Traits::value later() const { return Traits::make(); }
  struct inner {
    typename Traits::pointer link;
  };
  union {
    typename Traits::value item;
    char byte;
  } cell = {4};
  typename Traits::template rebind<N>::other rebound = shared;
};
static int five = 5;
template <typename V, typename N>
typename common<V, N>::Traits::pointer common<V, N>::shared = &five;

// The hash table of a library.
struct yes {
  static constexpr bool value = true;
};
struct options {
  typedef yes cached;
  static constexpr bool value = true;
};
template <typename V, bool C> struct hash_node {
  V v;
};
struct alloc_traits {
  template <typename T, typename U, typename = void> struct rebind {
    typedef typename T::template to<U> type;
  };
};
template <typename A, typename U>
using alloc_rebind = typename alloc_traits::template rebind<A, U>::type;
template <typename T> struct allocator {
  template <typename U> using to = allocator<U>;
  typedef T value;
};
template <typename A> struct hash_alloc {
  typedef typename A::value *node_ptr;
};
template <typename H, bool> struct code_base {
  typedef H code;
};
template <typename V, typename A, typename X, bool = X::value> struct map_base {
  using cached = typename X::cached;
  using table = hash_alloc<alloc_rebind<A, hash_node<V, cached::value>>>;
};
template <typename V, typename A, typename X>
class hash_table
    : map_base<V, A, X>,
      hash_alloc<alloc_rebind<A, hash_node<V, X::cached::value>>>,
      code_base<V, !X::cached::value> {
  using traits = X;
  using cached = typename traits::cached;
  using node_type = hash_node<V, cached::value>;
  using node_alloc = alloc_rebind<A, node_type>;
  using table = hash_alloc<node_alloc>;
  using node_ptr = typename table::node_ptr;
  using coded = code_base<V, !cached::value>;
  using code = typename coded::code;
  struct scoped {
    scoped(node_ptr n, table *b) : b(b), n(n) {}
    table *b;
    node_ptr n;
  };

public:
  int update(node_ptr n) {
    scoped s(n, this);
    return s.n->v;
  }
  bool equals(code);
  template <typename T> bool all(code, T);
};
template <typename V, typename A, typename X>
bool hash_table<V, A, X>::equals(typename hash_table<V, A, X>::code c) {
  return c == 3;
}
template <typename V, typename A, typename X>
template <typename T>
bool hash_table<V, A, X>::all(code c, T t) {
  return c == t;
}

// Variable templates with constraints.
template <typename T> struct plain {
  static constexpr bool value = false;
};
template <typename T> constexpr bool is_char = false;
template <> constexpr bool is_char<char> = true;
template <typename T> constexpr bool is_char<T *> = is_char<T>;
template <typename T, typename U = void> constexpr bool both = false;
template <typename T> constexpr bool both<T, decltype((void)T::value)> = true;
template <typename T, bool B = both<T>> struct pick {
  static constexpr int n = B ? 1 : 2;
};

// Braced initializers that hold a pack expansion.
template <typename T> struct held {
  T *lock;
  void unlock() {}
};
template <typename... Ls> int count(Ls &...ls) {
  held<int> all[] = {held<int>{&ls}...};
  int sizes[]{static_cast<int>(sizeof(ls))..., 7};
  const char names[sizeof...(Ls) + 1] = {(ls, 'x')...};
  held<int> braced[] = {{&ls}...};
  int n = -*braced[0].lock;
  for (auto &h : all)
    n += *h.lock;
  return n + sizes[sizeof...(Ls)] + names[0] - 'x';
}

int main() {
  common<char, int> c;
  if (!c.empty())
    return 1;
  int x = 7;
  c.set(&x);
  if (!c.other() || c.read() != 24)
    return 2;
  hash_table<int, allocator<char>, options> t;
  hash_node<int, true> n = {6};
  if (t.update(&n) != 6 || !t.equals(3) || !t.all(4, 4L))
    return 3;
  if (pick<int>::n != 2 || pick<plain<int>>::n != 1 || !is_char<char *>)
    return 4;
  int a = 1, b = 2;
  return count(a, b) == 9 ? 0 : 5;
}
