// Friends whose function or class template the source declares elsewhere.

// A specialization that a friend declaration names, declared ahead and defined
// in a later part of the namespace.
namespace streams {
template <typename C> class buffer;
template <typename C> int copy_all(buffer<C> *from, buffer<C> *to, bool &end);
template <> int copy_all(buffer<char> *from, buffer<char> *to, bool &end);

template <typename C> class buffer {
  friend int copy_all<>(buffer *, buffer *, bool &);
  C *data;
  int size;

public:
  buffer(C *d, int s) : data(d), size(s) {}
};

template <typename C> int copy_all(buffer<C> *from, buffer<C> *to, bool &end) {
  int n = 0;
  for (; n < from->size && n < to->size; ++n)
    to->data[n] = from->data[n];
  end = n == from->size;
  return n;
}
extern template class buffer<wchar_t>;
} // namespace streams

namespace streams {
template <> int copy_all(buffer<char> *from, buffer<char> *to, bool &end) {
  int n = 0;
  for (; n < from->size && n < to->size; ++n)
    to->data[n] = from->data[n] + 1;
  end = n == from->size;
  return n;
}

inline bool test() {
  char a[3] = {1, 2, 3}, b[3];
  int c[2] = {4, 5}, d[3];
  bool end = false, other = false;
  buffer<char> x(a, 3), y(b, 3);
  buffer<int> z(c, 2), w(d, 3);
  int n = copy_all(&x, &y, end) + copy_all(&z, &w, other);
  return n == 5 && end && other && b[2] == 4 && d[1] == 5;
}
} // namespace streams

// Class templates that a friend declaration of a class template names first.
namespace containers {
template <typename T> struct alloc {
  static int count() { return sizeof(T); }
};
template <typename T> class handle {
  T value = 3;
  template <typename K, typename V, typename A> friend class tree;
  template <typename K, K V, template <typename> class A> friend struct table;
  template <typename... Ks> friend class pack;
  template <typename K, typename V> friend int get(const handle<K> &, V);

public:
  template <typename U> struct inner {
    U other = 5;
    template <typename K, typename A> friend struct deep;
  };
};
template <typename K, typename V, typename A = alloc<V>> class tree;
template <typename K, typename V, typename A> class tree {
public:
  typedef A allocator;
  int read(const handle<K> &h) const { return h.value + A::count(); }
  template <typename W, typename B = alloc<W>> struct rebind {
    typedef tree<K, W, B> type;
  };
};
template <typename K, K V, template <typename> class A = alloc> struct table {
  int read(const handle<K> &h) { return h.value + V + A<K>::count(); }
};
template <typename... Ks> class pack {
public:
  int read(const handle<int> &h) { return h.value + sizeof...(Ks); }
};
template <typename K, typename A = alloc<alloc<K>>> struct deep {
  int read(const typename handle<K>::template inner<K> &i) {
    return i.other + A::count();
  }
};
template <typename K, typename V> int get(const handle<K> &h, V v) {
  return h.value + v;
}

inline bool test() {
  handle<int> h;
  handle<int>::inner<int> i;
  tree<int, char> t;
  tree<int, char>::rebind<short>::type r;
  table<int, 4> a;
  pack<int, char> p;
  deep<int> d;
  return t.read(h) == 4 && r.read(h) == 5 && a.read(h) == 11 &&
         p.read(h) == 5 && d.read(i) == 6 && get(h, 6) == 9;
}
} // namespace containers

// A friend declaration that is reached while the definition of its template is
// translated.
namespace pointers {
template <typename T> struct holder {
  T *p;
  template <typename U> holder(U u);
  int value() const;
};
struct shared {
  static int start() {
    holder<int> three(3);
    const int value = three.value();
    delete three.p;
    return value;
  }
};
class tag {
  template <typename T> friend class inplace;
  static const int &ti() noexcept {
    static const int t = 3;
    return t;
  }
};
template <typename T> class inplace {
  T v;

public:
  inplace(T v) : v(v) {}
  int get(const int &ti) { return ti == tag::ti() ? v : 1; }
};
template <typename T>
template <typename U>
holder<T>::holder(U u) : p(nullptr) {
  typedef inplace<U> sp;
  sp s(u);
  p = new T(s.get(3));
}
template <typename T> int holder<T>::value() const { return *p; }

inline bool test() { return shared::start() == 3; }
} // namespace pointers

// Friends that are member templates of the enclosing class.  A function needs
// the class with the friend declaration before the source reaches the member.
namespace views {
template <typename V> class elements {
public:
  auto first() { return iterator<true>(3); }
  auto last() { return sentinel<true>(); }

private:
  template <bool C> struct sentinel;
  template <bool C> class iterator {
    V value;
    template <bool> friend struct sentinel;

  public:
    explicit iterator(V v) : value(v) {}
  };
  template <bool C> struct sentinel {
    V distance(const iterator<C> &i) const { return 5 - i.value; }
    template <bool> friend struct sentinel;
  };
};
class numbers {
public:
  auto first() { return iterator<true>(3); }

private:
  template <bool C> struct sentinel;
  template <bool C> class iterator {
    int value;
    template <bool> friend struct sentinel;

  public:
    explicit iterator(int v) : value(v) {}
  };
  template <bool C> struct sentinel {
    int distance(const iterator<C> &i) const { return 7 - i.value; }
  };

public:
  int run() { return sentinel<true>().distance(first()); }
};

inline bool test() {
  elements<int> e;
  return e.last().distance(e.first()) == 2 && numbers().run() == 4;
}
} // namespace views

// Friends that are specializations of a member template
namespace members {
struct outer {
  template <class U> struct inner {
    template <class W> int read(const W &w) { return w.n; }
  };
};
template <class T> struct holder {
  template <class U> struct inner {
    template <class W> int read(const W &w) { return w.n; }
  };
};
template <class T> class user {
  friend struct outer::inner<int>;
  friend struct holder<char>::inner<T>;
  int n = 1;
};
class plain {
  friend struct outer::inner<long>;
  template <class U> friend struct outer::inner;
  friend struct holder<int>::inner<int>;
  int n = 2;
};
inline bool test() {
  user<int> u;
  plain p;
  return outer::inner<int>().read(u) == 1 &&
         outer::inner<long>().read(p) == 2 &&
         holder<char>::inner<int>().read(u) == 1 &&
         holder<int>::inner<int>().read(p) == 2;
}
} // namespace members

int main() {
  if (!streams::test())
    return 1;
  if (!containers::test())
    return 2;
  if (!pointers::test())
    return 3;
  if (!members::test())
    return 5;
  return views::test() ? 0 : 4;
}
