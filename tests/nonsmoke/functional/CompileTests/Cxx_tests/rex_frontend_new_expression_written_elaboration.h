// A new-expression in a template writes the elaboration of its dependent
// type: none for `rex_new_impl<P *>`, `typename` for the nested type.
template <class P> struct rex_new_impl {
  rex_new_impl(P) {}
};
template <class T> struct rex_new_traits {
  typedef T type;
};
template <int L> struct rex_new_owner {
  template <class P>
  rex_new_owner(P *p, int)
      : held(new rex_new_impl<P *>(p)),
        copy(new typename rex_new_traits<P>::type(*p)) {}
  void *held;
  void *copy;
};
