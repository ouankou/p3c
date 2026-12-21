// A class template in a header: the frontend stores its friend's definition
// in the enclosing namespace, not in the class.
namespace rex_n {
template <class T> struct rex_header_tree {
  int *begin() { return 0; }
  const int *begin() const { return 0; }
  friend bool operator==(const rex_header_tree &x, const rex_header_tree &y) {
    return x.begin() == y.begin();
  }
};
} // namespace rex_n
