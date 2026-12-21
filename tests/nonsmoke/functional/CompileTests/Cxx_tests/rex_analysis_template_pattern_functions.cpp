// A friend function defined in a class template whose type depends on the
// template is a pattern until a specialization of the class instantiates
// it: its calls through a dependent base, or to an overloaded member, stay
// unresolved in the pattern.  A friend whose type does not depend on the
// template is one function, and its written definition is that function's.
// A lambda's closure or a local class written in a function template is
// part of the template's pattern in the same way.

#include "rex_analysis_template_pattern_functions.h"

int rex_count(int n);

template <class T> struct rex_base {
  int size() const { return 1; }
};

template <class T> struct rex_tree : rex_base<T> {
  friend bool operator==(const rex_tree &x, const rex_tree &y) {
    return x.size() == y.size();
  }
  friend int rex_count(int n) { return n; }
};

struct rex_node {
  int kind() const { return 0; }
};

template <class T> int rex_bind(T *edge) {
  auto check = [edge](int k) { return edge->kind() == k; };
  struct rex_local {
    static int kind(T *node) { return node->kind(); }
  };
  return check(0) ? rex_local::kind(edge) : 1;
}

int main() {
  rex_tree<int> a, b;
  rex_n::rex_header_tree<int> c, d;
  rex_node n;
  return a == b && c == d ? rex_count(0) + rex_bind(&n) : 1;
}
