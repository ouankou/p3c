// A friend declaration of a member of a class template specialization names
// the specialization, as written.  At the end of the translation unit, Clang
// instantiates the member's definition into its most recent redeclaration,
// the friend here, and gives that declaration the pattern's qualifier, which
// spells `A<T>::`.

namespace rex_n {
template <class T> struct rex_a {
  rex_a(int);
  ~rex_a();
  void g();
  void h();
};
} // namespace rex_n

struct rex_b {
  friend rex_n::rex_a<int>::rex_a(int);
  friend rex_n::rex_a<int>::~rex_a();
  friend void rex_n::rex_a<int>::g();
  int s = 1;
};

template <class U> struct rex_c {
  friend void rex_n::rex_a<int>::h();
  int s = 1;
};
rex_c<long> rex_c_long;

template <class T> rex_n::rex_a<T>::rex_a(int) {
  rex_b b;
  (void)b.s;
}
template <class T> rex_n::rex_a<T>::~rex_a() {
  rex_b b;
  (void)b.s;
}
template <class T> void rex_n::rex_a<T>::g() {
  rex_b b;
  (void)b.s;
}
template <class T> void rex_n::rex_a<T>::h() { (void)rex_c_long.s; }

int main() {
  rex_n::rex_a<int> a(1);
  a.g();
  a.h();
  return 0;
}
