// A typedef can name a class template specialization before the explicit
// specialization that writes it.  The specialization's definition belongs to
// that later declaration, in its own place in the source.
template <class T> struct rex_named;

typedef rex_named<int> rex_named_int;

template <class T> struct rex_named {};

template <> struct rex_named<int> {
  int value;
  int read() const { return value; }
};

int rex_read_named() {
  rex_named_int named{3};
  return named.read();
}
