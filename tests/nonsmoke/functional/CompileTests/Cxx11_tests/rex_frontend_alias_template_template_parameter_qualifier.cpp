// A template template parameter of an alias template names the qualifier of a
// dependent type inside a template argument, as in libstdc++'s
// `_Bind::_Res_type_cv`.  The alias header's parameter identities belong to
// the alias's declaration scope while its type is built.
template <typename... T> struct R {};
template <class T> struct Id {
  typedef T type;
};

template <template <class> class Q> using first = R<typename Q<int>::type>;

template <typename S> struct B;
template <typename F, typename... A> struct B<F(A...)> {
  template <typename C, template <class> class Q>
  using cv = R<typename Q<F>::type, C, typename Q<A>::type...>;
};

int main() {
  first<Id> f;
  B<int(long)>::cv<int, Id> c;
  (void)f;
  (void)c;
  return 0;
}
