// Some nodes have no text of their own: the constructor list of a function, the
// member access in the call of a function object, and the class or function that
// an explicit instantiation instantiates.  The translator changes a declaration
// after them in the header, so the header is written from the AST.
#include "rex_unparser_implicit_header_nodes.h"

template struct S<int>;

int main() {
  S<int> s;
  return h(F()) + s.f(1) + g(0) != 4;
}
