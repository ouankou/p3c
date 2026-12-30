// The qualifiers of template arguments are written as in the source: in front
// of templates, of types, and of members of dependent types.
namespace shapes {
template <class T> struct outer {
  template <class U> struct inner {
    T t;
    U u;
  };
  template <class U> using pointer = U *;
  struct plain {
    T t;
  };
  struct in {
    template <class U> struct deep {
      U u;
    };
  };
};
template <class T> struct box {
  T u;
};
} // namespace shapes
using shapes::outer;

template <template <class> class X, class T = int> struct holder {
  X<T> x;
};
template <class T> struct value {
  T x;
};

// Members of a class template
template <class T> struct members {
  typedef outer<T> O;
  template <class U> struct own {
    U u;
  };
  holder<outer<T>::template inner> a;
  holder<outer<int>::inner> b;
  holder<shapes::outer<int>::inner> c;
  holder<::shapes::outer<T>::in::template deep> d;
  holder<O::template inner> e;
  holder<own> f;
  holder<members::template own> g;
  holder<shapes::box> h;
  holder<outer<T>::template pointer> i;
  value<typename shapes::outer<T>::plain> j;
  value<typename outer<T>::template inner<T>> k;
  value<shapes::outer<int>::inner<int>> l;
  value<const typename outer<T>::plain *> m;
};

// Functions
template <class T> int last(holder<T::template inner> h) { return h.x.u; }
template <class T> int local() {
  using shapes::box;
  holder<outer<T>::template inner> a = {{1, 2}};
  holder<box> b = {{3}};
  value<typename outer<T>::plain> c = {{4}};
  return a.x.u * 100 + b.x.u * 10 + c.x.t;
}

// Names from inside and outside of a class and a namespace
struct owner {
  template <class U> struct inner {
    U u;
  };
  holder<inner> *next;
};
holder<owner::inner> first = {{4}};
namespace shapes {
holder<outer<int>::inner> second = {{5, 6}};
holder<box> third = {{7}};
} // namespace shapes

int main() {
  members<int> m = {{{1, 2}},   {{3, 4}}, {{5, 6}},   {{7}},     {{8, 9}},
                    {{10}},     {{11}},   {{12}},     {nullptr}, {{13}},
                    {{14, 15}}, {{16, 17}}, {nullptr}};
  if (m.a.x.u != 2 || m.b.x.u != 4 || m.c.x.u != 6 || m.d.x.u != 7 ||
      m.e.x.u != 9 || m.f.x.u != 10 || m.g.x.u != 11 || m.h.x.u != 12 ||
      m.i.x != nullptr || m.j.x.t != 13 || m.k.x.u != 15 || m.l.x.u != 17 ||
      m.m.x != nullptr)
    return 1;
  holder<outer<int>::inner> h = {{1, 2}};
  holder<shapes::outer<char>::inner> i = {{'a', 3}};
  if (last<outer<int>>(h) != 2 || last<outer<char>>(i) != 3 ||
      local<char>() != 234)
    return 2;
  if (first.x.u != 4 || shapes::second.x.u != 6 || shapes::third.x.u != 7)
    return 3;
  return 0;
}
