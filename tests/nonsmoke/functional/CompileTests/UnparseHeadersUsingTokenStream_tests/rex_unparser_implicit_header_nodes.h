// Included by rex_unparser_implicit_header_nodes.C.
struct F {
  int   operator()() const { return 3; }
};

template <class T> struct S {
  T c;
  T f(T t) { return t; }
};
template <class T> T g(T t) { return t; }
template <class T> int v = 1;

extern template struct S<int>;
template struct S<long>;
template int g(int);
template int v<char>;

inline int h(F f) {
  int   before = f();
  // header marker
  int h_rename_me = before;
  return   h_rename_me;
}
