// A lambda's closure type is the template argument of a class template
// instantiation the source never writes.  The closure type has no C++
// spelling: the frontend records the one Clang gives it, and a semantic node
// that names the type writes that spelling.
template <class F> struct rex_box {
  F f;
};

template <class F> rex_box<F> rex_make(F f) { return rex_box<F>{f}; }

int main() {
  rex_make([] {});
  return 0;
}
