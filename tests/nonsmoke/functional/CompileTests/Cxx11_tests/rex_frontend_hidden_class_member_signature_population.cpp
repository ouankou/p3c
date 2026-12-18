# 1 "rex_frontend_hidden_class_member_signature_population.cpp"
// A class from a system header region is hidden from the output.  A use can
// reach its copy constructor before the class is populated, and that
// constructor's noexcept specification names a field of the class.
# 1 "/usr/include/rex_hidden_iterator.h" 1 3
struct BI {
  int *p;
};
template <class It> struct rev {
  It current;
  rev(const rev &x) noexcept(noexcept(It(x.current))) : current(x.current) {}
  explicit rev(It x) : current(x) {}
  static rev<BI> make();
};
template <class T, class A> struct V {};
template <class A> struct V<bool, A> {
  typedef rev<BI> reverse_iterator;
  reverse_iterator rb() { return reverse_iterator(BI()); }
};
# 21 "rex_frontend_hidden_class_member_signature_population.cpp" 2
int main() {
  V<bool, int> v;
  (void)v.rb();
  return 0;
}
